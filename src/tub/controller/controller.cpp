#include "controller.h"
#include "defaults.h"

#include <syslog.h>
#include <cmath>

using namespace std;
using namespace std::chrono;
using namespace tub;

namespace {
    using clock = std::chrono::steady_clock;

	constexpr controller_timer_state relative_timers(const controller_timer_state& epoch_offsets, clock::time_point time = clock::now())
	{
		auto relative_seconds = [t = time.time_since_epoch()](int seconds_since_epoch)
		{
			if (seconds_since_epoch == controller_timer_state::none()) {
				return controller_timer_state::none();
			}

			return static_cast<int>(duration_cast<seconds>(t - seconds(seconds_since_epoch)).count());
		};

		auto since_timeout = relative_seconds(epoch_offsets.until_timeout);
		auto since_cycle_start = relative_seconds(epoch_offsets.until_next_filtration_cycle);

		return {
			.until_timeout = since_timeout == controller_timer_state::none() ? since_timeout : -since_timeout,
			.since_flow_started = relative_seconds(epoch_offsets.since_flow_started),
			.since_flow_stopped = relative_seconds(epoch_offsets.since_flow_stopped),
			.since_heater_active = relative_seconds(epoch_offsets.since_heater_active),
			.until_next_filtration_cycle = since_cycle_start == controller_timer_state::none() ? since_cycle_start : -since_cycle_start,
			.next_cycle_duration = epoch_offsets.next_cycle_duration
		};
	}

	controller_input_state read_inputs(const tub::sensors& sensors, const tub::relays& relays) noexcept
	{
		controller_input_state state = {};
        state.intake_temperature = sensors.water_temperature();
        state.heater_temperature = sensors.heater_temperature();
        state.temp_sensor_voltage = sensors.temp_sensor_voltage();
        state.overheat_sensor_voltage = sensors.overheat_sensor_voltage();

        if (sensors.ready()) {
		    state.flags |= sensors_ready;
        }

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

    constexpr device_faults check_faults(
			const controller_input_state& input,
			const controller_timer_state& timers) noexcept
	{
        device_faults faults = {};

        if ((input.flags & flow_active) && !(input.flags & flow_detected) &&
			(timers.since_flow_started > flow_switch_close_delay()))
		{
			faults |= no_flow_fault;
		}

        if (!(input.flags & flow_active) && (input.flags & flow_detected) &&
			timers.since_flow_stopped > flow_switch_open_delay())
		{
			faults |= flow_switch_fault;
        }

        if (input.heater_temperature > overheat_temperature() ||
			input.intake_temperature > overheat_temperature())
		{
            faults |= overheat_fault;
        }

        if (input.heater_temperature > critical_temperature() ||
			input.intake_temperature > critical_temperature())
		{
            faults |= critical_overheat_fault;
        }

        return faults;
	}

	constexpr controller_output_state prepare_outputs(
			const controller_input_state& inputs,
			const controller_timer_state& timers,
			const user_controls& controls,
			const controller_config& config)
	{
		controller_output_state output = {};

		output.faults = check_faults(inputs, timers);
		output.target_temperature = config.setpoints[config.current_setpoint];

		// temperature controled outputs
		bool heat_required = (inputs.flags & sensors_ready) &&
			inputs.intake_temperature < output.target_temperature;

		if (heat_required) {
			output.flags |= under_temperature;
		}

        if (heat_required || timers.since_heater_active < heater_cooldown_time()) {
			// continue to run the pump for a few seconds after heater shut off (otherwise the
			// heater temperature briefly spikes)
            output.flags |= activate_flow;
        }

		bool heat_available =
			!(output.faults & (overheat_fault | critical_overheat_fault)) &&
			(inputs.flags & flow_detected);

        if (heat_required && heat_available) {
            output.flags |= activate_heater;
        }

		// manual overrides
        if (controls.flow != pump_speed::off) {
            output.flags |= activate_flow;
        }

        if (controls.flow == pump_speed::rapid) {
            output.flags |= activate_rapid_flow;
        }

        if (controls.jets != pump_speed::off) {
            output.flags |= activate_jets;
        }

        // activate pumps according to filtration schedule
        if (timers.until_next_filtration_cycle != controller_timer_state::none() &&
			timers.until_next_filtration_cycle < 0 &&
			timers.until_next_filtration_cycle > -timers.next_cycle_duration)
		{
            output.flags |= filtration_cycle;
            output.flags |= activate_flow;

			// also activate the secondary pumps briefly
			if (timers.until_next_filtration_cycle > -10) {
				output.flags |= activate_jets;
			}
        }

		return output;
	}
}

controller::controller(
		tub::relays& relays,
		tub::sensors& sensors,
		tub::config_storage& store) :
	_status_change([](auto) {}),
	_relays(&relays),
	_sensors(&sensors),
	_store(&store),
    _controls(default_controls()),
    _config(default_configuration())
{
}

controller::~controller() = default;

const controller_config& controller::configuration() const noexcept
{
    return _config;
}

const user_controls& controller::controls() const noexcept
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
	return relative_timers(_timers);
}

void controller::configure(controller_config config) noexcept
{
    config.control_timeout = clamp<seconds>(seconds(config.control_timeout), 60s, 6h).count();

    int setpoint_count = partition(
        begin(config.setpoints), end(config.setpoints),
        [](float sp) { return sp != 0.0f; }
    ) - begin(config.setpoints);

    setpoint_count = max(setpoint_count, 1);

    for (int i = 0; i < setpoint_count; ++i) {
        config.setpoints[i] = clamp(config.setpoints[i], minimum_temperature(), maximum_temperature());
    }

    config.current_setpoint = min(config.current_setpoint, setpoint_count);

	sanitise_filtration_config(begin(config.filtration_schedule), end(config.filtration_schedule));

	_config = config;
	// _store->write(_config);

    prepare_filtration_job();
}

void controller::control(user_controls controls) noexcept
{
    if (_controls.flow == pump_speed::off && controls.flow != pump_speed::off) {
        reset_timeout();
    }

    if (_controls.jets == pump_speed::off && controls.jets != pump_speed::off) {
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

	_inputs = read_inputs(*_sensors, *_relays);
	commit_update(prepare_outputs(_inputs, timers, _controls, _config), now);

	update_relays();
}

void controller::update_relays()
{
	_relays->activate_circulation_pump(_outputs.flags & activate_flow);
    _relays->activate_high_speed(_outputs.flags & activate_rapid_flow);
	_relays->activate_heater(_outputs.flags & activate_heater);
	_relays->activate_jets(_outputs.flags & activate_jets);
}

void controller::commit_update(const controller_output_state& new_output, clock::time_point time)
{
	auto& old_output = _outputs;

    auto set_flags = ~old_output.flags & new_output.flags;
    auto cleared_flags = old_output.flags & ~new_output.flags;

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

    if (set_flags & activate_jets) {
        notify(notification_type::jet_activation);
    }

	auto now = static_cast<int>(duration_cast<seconds>(time.time_since_epoch()).count());
    if (set_flags & activate_flow) {
		_timers.since_flow_started = now;
		_timers.since_flow_stopped = controller_timer_state::none();
    }

    if (cleared_flags & activate_flow) {
        _timers.since_flow_stopped = now;
		_timers.since_flow_started = controller_timer_state::none();
    }

    if (new_output.flags & activate_heater) {
		_timers.since_heater_active = now;
    }

    if (cleared_flags & filtration_cycle) {
        prepare_filtration_job();
    }

	_outputs = new_output;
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

void controller::prepare_filtration_job()
{
    int time_until_due = controller_timer_state::none();
    auto* next_job = next_filtration_job(
            begin(_config.filtration_schedule),
            end(_config.filtration_schedule),
            time_until_due);

    if (next_job) {
        auto now = duration_cast<seconds>(clock::now().time_since_epoch()).count();
        _timers.until_next_filtration_cycle = static_cast<int>(now + time_until_due);
        _timers.next_cycle_duration = next_job->duration;
    } else {
        _timers.until_next_filtration_cycle = controller_timer_state::none();
        _timers.next_cycle_duration = 0;
    }
}
