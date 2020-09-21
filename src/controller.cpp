#include "tub/controller.h"
#include <syslog.h>

using namespace std;
using namespace std::chrono;
using namespace tub;

namespace {
    using clock = std::chrono::steady_clock;

	filtration_config sanitse_filtration_config(filtration_config schedule)
	{
		schedule.count = min(filtration_config::max_count, schedule.count);

		// clamp inputs to sensible values
		for (int i = 0; i < filtration_config::max_count; ++i) {
			auto& entry = schedule.entries[i];
			if (i >= count) {
				entry.start_time = 0;
				entry.duration = 0;
			} else {
				entry.start_time = clamp(entry.start_time, 0, 60 * 60 * 24);
				entry.duration = clamp(entry.duration, 0, 60);
			}
		}

		auto first = begin(schedule.entries);
		auto last = first + count;

		// sort by time
		sort(first, last, [](const auto& a, const auto& b) {
			return a.start_time < b.start_time;
		});

		// remove any overlaps
		auto merge_overlaping_entries = [](auto a, auto b) {
			return {
				.start_time = a.start_time,
				.duration = (b.start_time + b.duration) - a.start_time
			};
		};

		auto next = first;
		while (next != last) {
			next = adjacent_find(next, last, [](const auto& a, const auto& b) {
				return a.start_time == b.start_time || a.start_time + a.duration > b.start_time;
			});

			if (next != last) {
				*(next + 1) = merge_overlaping_entries(*next, *(next + 1));
				last = shift_left(next, last, 1);
				--schedule.count;
			}
		}
	}

	int seconds_since_midnight()
	{
		// this is rather horrible
		time_t now = system_clock::to_time_t(system_clock::now());
		tm now_tm = *localtime(&now);
		return (now_tm.tm_hour * 60 * 60) + (now_tm.tm_min * 60) + now_tm.tm_sec;
	}

    constexpr bool heat_available(const controller_input_state& inputs, device_faults faults) noexcept
    {
		return (
			!(faults & (overheat_fault | critical_overheat_fault)) &&
			(inputs.flags & flow_detected)
		);
    }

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

		return {
			.until_timeout = since_timeout == controller_timer_state::none() ? since_timeout : -since_timeout,
			.since_flow_started = relative_seconds(epoch_offsets.since_flow_started),
			.since_flow_stopped = relative_seconds(epoch_offsets.since_flow_stopped)
		};
	}

	controller_input_state read_inputs(const tub::sensors& sensors, const tub::relays& relays) noexcept
	{
		controller_input_state state;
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
        device_faults faults;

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
			const tub_controls& controls,
			const tub_config& config)
	{
		controller_output_state output;

		output.faults = check_faults(inputs, timers);
		output.target_temperature = config.setpoints.entries[config.current_setpoint];

		// temperature controled outputs
		bool heat_required = (inputs.flags & sensors_ready) &&
			inputs.intake_temperature < output.target_temperature;

		if (heat_required) {
			output.flags |= under_temperature;
		}

        if (heat_required || timers.since_heater_active < heater_cooldown_time()) {
            output.flags |= activate_flow;
        }

        if (heat_required && heat_available(inputs, output.faults)) {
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

		return output;
	}
}

controller::controller(tub::relays& relays, tub::sensors& sensors) :
	_status_change([](auto) {}),
	_relays(&relays),
	_sensors(&sensors)
{
}

controller::~controller() = default;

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
	return relative_timers(_timers);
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

	config.filtration_schedule = sanitse_filtration_config(config.filtration_schedule);

	// auto time_of_day = seconds_since_midnight();
	// auto next = find_if(
	// 		begin(config.filtration_schedule.entries),
	// 		begin(config.filtration_schedule.entries) + config.filtration_schedule.count,
	// 		[](const auto& entry) { entry.start_time < time_of_day; });

    // TODO: write to EEPROM
    _config = config;
}

void controller::control(tub_controls controls) noexcept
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
