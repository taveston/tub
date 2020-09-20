#include "tub/controller/logic_controller.h"
#include <syslog.h>

using namespace std;
using namespace std::chrono;
using namespace tub;

namespace {
    using clock = std::chrono::steady_clock;

    clock::duration until_shut_off(const tub_status& state, clock::time_point now) noexcept
    {
        auto timeout = seconds(state.pump_timeout) - now.time_since_epoch();
        if (timeout < 0s) {
            return 0s;
        } else {
            return timeout;
        }
    }

    clock::duration since_flow_start(const tub_status& state, clock::time_point now) noexcept
    {
        return clock::duration(now.time_since_epoch() - seconds(state.since_flow_started));
    }

    clock::duration since_flow_stop(const tub_status& state, clock::time_point now) noexcept
    {
        return clock::duration(now.time_since_epoch() - seconds(state.since_flow_started));
    }

    float current_setpoint(const tub_config& config) noexcept
    {
        return config.setpoints.entries[config.current_setpoint];
    }

    bool heat_available(const tub_status& state) noexcept
    {
        if (state.faults & (overheat_fault | heater_jam)) {
            return false;
        }

        if (state.device & flow_detected) {
            return true;
        }

        return false;
    }

    fault_state update_faults(const tub_status& state) noexcept
    {
        fault_state faults;
		auto now = clock::now();

        if ((state.device & flow_pump) && !(state.device & flow_detected)) {
            if (since_flow_start(state, now) > seconds(flow_switch_close_delay())) {
                faults |= no_flow_fault;
            }
        }

        if (!(state.device & flow_pump) && (state.device & flow_detected) &&
					since_flow_stop(state, now) > seconds(flow_switch_open_delay())) {
			faults |= flow_switch_fault;
        }

        if (state.heater_temperature > overheat_temperature()) {
            faults |= overheat_fault;
        }

        if (state.heater_temperature > critical_temperature()) {
            faults |= heater_jam;
        }

        return faults;
    }

    logic_state update_logic(const tub_status& state, const tub_controls& controls) noexcept
    {
		logic_state logic;

        if ((state.device & under_temperature) && heat_available(state)) {
            logic |= require_heat;
        }

        if (state.device & under_temperature) {
            logic |= require_normal_flow;
        }

        if (controls.flow == pump_speed::normal) {
            logic |= require_normal_flow;
        }

        if (controls.flow == pump_speed::rapid) {
            logic |= require_rapid_flow;
        }

        if (controls.jets != pump_speed::off) {
            logic |= require_jets;
        }

        return logic;
    }

    tub_status update_status(
            tub_status state,
            const tub_config& config,
			const tub_controls& controls,
            const tub_sensors& sensors,
            const relay_controller& relays) noexcept
    {
        state.intake_temperature = sensors.water_temperature();
        state.heater_temperature = sensors.water_temperature();
        state.temp_sensor_voltage = sensors.temp_sensor_voltage();
        state.overheat_sensor_voltage = sensors.overheat_sensor_voltage();
        state.current_setpoint = current_setpoint(config);
        state.device = device_state();

        if (sensors.flow_detected()) {
            state.device |= flow_detected;
        }
        if (relays.heater_active()) {
            state.device |= heater;
        }

        if (relays.circulation_active()) {
            if (relays.high_speed_active()) {
                state.device |= flow_rapid;
            } else {
                state.device |= flow_normal;
            }
        }

        if (relays.jets_active()) {
            state.device |= jet_pumps;
        }

        if (sensors.ready() && sensors.temperature() < current_setpoint(config)) {
            state.device |= under_temperature;
        }

        state.faults = update_faults(state);
        state.logic = update_logic(state, controls);

        return state;
    }
}

logic_controller::logic_controller(relay_controller& relays, tub_sensors& sensors) :
	_relays(&relays),
	_sensors(&sensors),
	_status_change([](auto) {}),
    _config(default_configuration(),
    _controls(default_controls())
{
}

tub_config logic_controller::configuration() const noexcept
{
    return _config;
}

tub_status logic_controller::status() const noexcept
{
    auto now = clock::now();
    auto state = _status;
    state.pump_timeout = duration_cast<seconds>(until_shut_off(state, now)).count();
    state.since_flow_started = duration_cast<seconds>(since_flow_start(state, now)).count();
    state.since_flow_stopped = duration_cast<seconds>(since_flow_stop(state, now)).count();
    return state;
}

tub_controls logic_controller::controls() const noexcept
{
    return _controls;
}

void logic_controller::configure(tub_config config) noexcept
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

void logic_controller::control(tub_controls controls) noexcept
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

void logic_controller::subscribe(status_callback cb) noexcept
{
	_status_change = move(cb);
}

void logic_controller::update()
{
    _sensors->sample();
    check_timeout();
    commit_update(update_status(_status, _config, _controls, *_sensors, *_relays));
    set_outputs();
}

void logic_controller::set_outputs()
{
	_relays->activate_circulation_pump(_status.logic & require_flow);
    _relays->activate_high_speed(_status.logic & require_rapid_flow);
	_relays->activate_heater(_status.logic & require_heat);
	_relays->activate_jets(_status.logic & require_jets);
}

void logic_controller::commit_update(tub_status new_state)
{
    const auto& old_state = _status;

    auto new_device_flags = ~old_state.device & new_state.device;
    auto cleared_device_flags = old_state.device & ~new_state.device;

    if (new_device_flags & under_temperature) {
        notify(notification_type::heat_requested);
    }

    if (cleared_device_flags & under_temperature) {
        notify(notification_type::ready);
    }

    auto new_logic_flags = ~old_state.device & new_state.device;
    if (new_logic_flags & require_heat) {
        notify(notification_type::heat_supplied);
    }

    if (~old_state.faults & new_state.faults) {
        notify(notification_type::fault);
    }

    if (new_device_flags & flow_pump) {
        new_state.since_flow_started = duration_cast<seconds>(clock::now().time_since_epoch()).count();
    }

    if (cleared_device_flags & flow_pump) {
        new_state.since_flow_stopped = duration_cast<seconds>(clock::now().time_since_epoch()).count();
    }


    _status = new_state;
}

void logic_controller::check_timeout() {
    // Reset controls when timeout elapses.
	if (controls() != default_controls() && until_shut_off(_status, clock::now()) == 0s) {
		notify(notification_type::timeout);
        control({
            .flow = pump_speed::off,
            .jets = pump_speed::off
        });
	}
}

void logic_controller::clear_timeout() noexcept
{
    _status.pump_timeout = 0;
}

void logic_controller::reset_timeout() noexcept
{
    _status.pump_timeout = duration_cast<seconds>(
			clock::now().time_since_epoch() + 
			seconds(_config.control_timeout)
		).count();
}

void logic_controller::notify(notification_type status) const
{
    _status_change(status);
}
