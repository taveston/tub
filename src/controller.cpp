#include "tub/controller/controller.h"
#include <syslog.h>

using namespace std;
using namespace std::chrono;
using namespace tub;

namespace {
    using clock = std::chrono::steady_clock;

    constexpr bool heat_available(const input_state& inputs, fault_state faults) noexcept
    {
		return (
			!(faults & (overheat_fault | critcial_overheat_fault)) &&
			(inputs.flags & flow_detected)
		);
    }

	constexpr controler_timer_state relative_timers(const controler_timer_state& epoch_offsets, clock::time_point time = clock::now())
	{
		auto relative_seconds = [auto t = time.time_since_epoch()](int seconds_since_epoch)
		{
			return duration_cast<seconds>(t - seconds(seconds_since_epoch)).count();
		};

		return {
			.pump_timeout = relative_seconds(epoch_offsets.pump_timeout),
			.since_flow_started = relative_seconds(epoch_offsets.since_flow_started),
			.since_flow_stopped = relative_seconds(epoch_offsets.since_flow_stopped)
		};
	}

	constexpr controler_input_state read_inputs(const tub::sensors& sensors, const tub::relays& relays) noexcept
	{
		controler_input_state state;
		state.flags.sensors_ready = sensors.ready();
        state.intake_temperature = sensors.water_temperature();
        state.heater_temperature = sensors.heater_temperature();
        state.temp_sensor_voltage = sensors.temp_sensor_voltage();
        state.overheat_sensor_voltage = sensors.overheat_sensor_voltage();

        if (sensors.flow_detected()) {
            state.flags |= flow_detected;
        }

        if (relays.heater_active()) {
            state.flags |= heater_active;
        }

        if (relays.circulation_active()) {
            if (relays.high_speed_active()) {
                state.flags |= flow_active_rapid;
            } else {
                state.flags |= flow_active_normal;
            }
        }

        if (relays.jets_active()) {
            state.flags |= jets_active;
        }

		return state;
	}

    constexpr fault_state check_faults(
			const controler_input_state& input,
			const controler_timer_state& timers) noexcept
	{
        fault_state faults;

        if ((input.flags & flow_active) && !(state.device & flow_detected) &&
			(timers.since_flow_start > flow_switch_close_delay())
		{
			faults |= no_flow_fault;
		}

        if (!(input.flags & flow_pump) && (input.flags & flow_detected) &&
			timers.since_flow_stopped > flow_switch_open_delay())
		{
			faults |= flow_switch_fault;
        }

        if (input.heater_temperature > overheat_temperature() ||
			input.water_temperature > overheat_temperature())
		{
            faults |= overheat_fault;
        }

        if (input.heater_temperature > critical_temperature() ||
			input.water_temperature > critical_temperature())
		{
            faults |= heater_jam;
        }

        return faults;
	}

	constexpr controler_output_state prepare_outputs(
			const controler_timer_state& inputs,
			const controler_timer_state& timers,
			const tub_controls& controls,
			const tub_config& config)
	{
		controller_output_state output;

		output.faults = check_faults(inputs, timers);
		output.target_temperature = config.setpoints.entries[config.current_setpoint];

		bool heat_required = input.intake_temperature < output.target_temperature;

		if (heat_required) {
			output.flags |= under_temperature;
		}

        if (heat_required) {
            output.flags |= activate_flow;
        }

        if (heat_required && heat_available(inputs, faults)) {
            output.flags |= activate_heater;
        }

        if (controls.flow != pump_speed::off) {
            output.flags |= activate_flow;
        }

        if (controls.flow == pump_speed::rapid) {
            output.flags |= activate_rapid_flow;
        }

        if (controls.jets != pump_speed::off) {
            output.flags |= activate_jets;
        }

		return output;
	}
}

controller::controller(relay_controller& relays, tub_sensors& sensors) :
	_relays(&relays),
	_sensors(&sensors),
	_status_change([](auto) {})
{
	clear_timeout();
}

const tub_config& controller::configuration() const noexcept
{
    return _config;
}

const tub_controls& controller::controls() const noexcept
{
    return _controls;
}

const controller_input_state& controller::inputs() const noexcept
{
	return _inputs;
}

const controller_output_state& controller::outputs() const noexcept
{
	return _outputs;
}

controller_timer_state controller::timers() const noexcept
{
	return relative_timers(_timers)
}

void controller::configure(tub_config config) noexcept
{
    config.control_timeout = clamp<seconds>(seconds(config.control_timeout), 60s, 6h).count();

    config.setpoints.count = min(
        setpoint_config::max_count,
        config.setpoints.count
    );
    config.current_setpoint = min(
        config.current_setpoint,
        config.setpoints.count - 1
    );

    for (auto& setpoint : config.setpoints.entries) {
        setpoint = clamp(setpoint, minimum_temperature(), maximum_temperature());
    }

    config.filtration_schedule.count = min(
        filtration_config::max_count,
        config.filtration_schedule.count
    );

    for (auto& entry : config.filtration_schedule.entries) {
        entry.start_time = max(entry.start_time, 0);
        entry.duration = max(entry.start_time, 0);
    }

    // TODO: write to EEPROM
    _config = config;
}

void controller::control(tub_controls controls) noexcept
{
    if (_controls.flow == pump_speed::off && controls.flow != pump_speed::off) {
        notify(notification_type::pump_activation);
        reset_timeout();
    }

    if (_controls.jets == pump_speed::off && controls.jets != pump_speed::off) {
        notify(notification_type::jet_activation);
        reset_timeout();
    }

    if (controls == default_controls()) {
        clear_timeout();
    }

    _controls = controls;
}

void controller::subscribe(status_callback cb) noexcept
{
	_status_change = move(cb);
}

void controller::update()
{
    _sensors->sample();

	auto now = clock::now();

	auto timers = relative_timers(_timers, now);
    check_timeout(timers.until_timeout);

	_inputs = read_inputs(_sensors, _relays);
	commit_update(prepare_outputs(_inputs, timers, _controls, _config), now);

	update_relays();
}

void controller::update_relays()
{
	_relays->activate_circulation_pump(_status.logic & require_flow);
    _relays->activate_high_speed(_status.logic & require_rapid_flow);
	_relays->activate_heater(_status.logic & require_heat);
	_relays->activate_jets(_status.logic & require_jets);
}

void controller::commit_update(const controler_output_state& new_output, clock::time_point time) const
{
	auto& old_output = _outputs;

    auto set_flags = ~old_output.flags & new_output.flags;
    auto cleared_flags = old_outut.flags & ~new_output.flags;

    if (set_flags & under_temperature) {
		notify(notification_type::heat_requested);
    }

    if (cleared_flags & under_temperature) {
		notify(notification_type::ready);
    }

    if (set_flags & activate_heater) {
        notify(notification_type::heat_supplied);
    }

    if (~old_output.faults & new_output.faults) {
        notify(notification_type::fault);
    }

    if (set_flags & activate_flow) {
		_timers.since_flow_started = duration_cast<seconds>(now.time_since_epoch()).count();
		_timers.since_flow_stopped = controller_timer_state::none();
    }

    if (cleared_flags & activate_flow) {
        _timers.since_flow_stopped = duration_cast<seconds>(now.time_since_epoch()).count();
		_timers.since_flow_started = controller_timer_state::none();
    }
}

void controller::clear_timeout() noexcept
{
    _timers.until_timeout = controller_timer_state::none();
}

void controller::reset_timeout() noexcept
{
    _timers.until_timeout = duration_cast<seconds>(
		clock::now().time_since_epoch() +
		seconds(_config.control_timeout)
	).count();
}

void controller::check_timeout(int seconds_until_timeout) {
    // Reset controls when timeout elapses.
	if (seconds_until_timeout != controller_timer_state::none() && seconds_until_timeout <= 0) {
		clear_timeout();

		notify(notification_type::timeout);
        control({
            .flow = pump_speed::off,
            .jets = pump_speed::off
        });
	}
}

void controller::notify(notification_type status) const
{
    _status_change(status);
}
