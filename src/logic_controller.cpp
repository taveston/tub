#include "tub/controller/logic_controller.h"

using namespace std;
using namespace tub;

namespace {
    using clock = std::chrono::steady_clock;

    clock::duration until_shut_off(const tub_status& state, clock::time_point now) noexcept
    {
        auto timeout = seconds(state.control_timeout) - now;
        if (timeout < 0s) {
            return 0s;
        } else {
            return timeout;
        }
    }

    clock::duration since_flow_start(const tub_status& state, clock::time_point now) noexcept
    {
        return now - seconds(state.since_flow_started);
    }

    clock::duration since_flow_stop(const tub_status& state, clock::time_point now) noexcept
    {
        return now - seconds(state.since_flow_stopped);
    }

    float logic_controller::current_setpoint(const tub_config& config) noexcept
    {
        return config_.setpoints[config_.current_setpoint];
    }

    bool logic_controller::heat_available(const tub_status& state) noexcept
    {
        if (state.fault & (fault_state::overheat_fault | fault_state::heater_jam)) {
            return false;
        }

        if (state.device & device_state::flow_detected) {
            return true;
        }

        return false;
    }

    fault_state logic_controller::update_faults(const tub_status& state) noexcept
    {
        // perhaps these should be cleared manually?
        auto faults = fault_state::none;

        if ((state.device & device_state::flow_pump) && !(state.device & device_state::flow_detected)) {
            if (since_flow_start(state) > flow_switch_close_delay()) {
                faults |= fault_state::no_flow_fault;
            }
        }

        if (!(state.device & device_state::flow_pump) && (state.device & device_state::flow_detected)) {
            auto cut_off_duration = clock::now() - _pump_cut_off_time;
            if (since_flow_stop(state) > flow_switch_open_delay()) {
                faults |= fault_state::flow_switch_fault;
            }
        }

        if (state.heater_temperature > overheat_temperature()) {
            faults |= fault_state::overheat_fault;
        }

        if (state.heater_temperature > critical_temperature()) {
            faults |= fault_state::heater_jam;
        }

        return state;
    }

    logic_state logic_controller::update_logic(const tub_status& state) noexcept
    {
        state.logic = logic_state::none;

        if ((state.device & device_state::under_temperature) & heat_available(state)) {
            state.logic |= logic_state::require_heat;
        }

        if (state.device & device_state::under_temperature) {
            state.logic |= logic_state::require_low_flow;
        }

        if (_controls.circulation == pump_speed::normal) {
            state.logic |= logic_state::require_low_flow;
        }

        if (_controls.circulation == pump_speed::rapid) {
            state.logic |= logic_state::require_high_flow;
        }

        if (_controls.jets != pump_speed::off) {
            state.logic |= logic_state::require_jets;
        }

        return state;
    }

    tub_status logic_controller::update_status(
            tub_status state,
            const tub_config& config,
            const tub_sensors& sensors,
            const relay_contrller& relays) noexcept
    {
        state.intake_temperature = sensors->temperature();
        state.heater_temperature = 0;
        state.device_state = device_state::none;

        if (sensors.has_flow()) {
            state.device_state |= device_state::flow_detected;
        }
        if (relays.heater_active()) {
            state.device_state |= device_state::heater;
        }

        if (relays.circulation_active()) {
            if (relays.high_speed_active()) {
                state.device_state |= device_state::flow_rapid;
            } else {
                state.device_state |= device_state::flow_normal;
            }
        }

        if (relays.jets_active()) {
            state.device_state |= device_state::jet_pumps;
        }

        if (sensors.ready() && sensors.temperature() < current_setpoint(config)) {
            state.device_state |= device_state::under_temperature;
        }

        state.faults = update_faults(state);
        state.logic = update_logic(state);

        return state;
    }
}

logic_controller::logic_controller(relay_controller& relays, tub_sensors& sensors) :
	_relays(&relays),
	_sensors(&sensors),
	_status_change([](const char*) {})
{
}

tub_configuration logic_controller::configuration() const noexcept
{
    return _controls;
}

tub_status logic_controller::status() const noexcept
{
    auto now = clock::now();
    auto state = status();
    state.control_timeout = seconds(until_shut_off(state, now));
    state.since_flow_started = seconds(since_flow_start(state, now));
    state.since_flow_stopped = seconds(since_flow_stop(state, now));
    return state;
}

tub_control logic_controller::controls() const noexcept
{
    return _config;
}

void logic_controller::configure(tub_configuration config) noexcept
{
    config.control_timeout = clamp(seconds(config.control_timeout), 60s, 6h).count();

    config.setpoints.count = min(
        setpoint_config::max_entries(),
        config.setpoints.count
    );
    config.setpoints.current_setpoint = min(
        config.setpoints.current_setpoint,
        config.setpoints.count - 1
    );

    for (auto& setpoint : config.setpoints) {
        setpoint = clamp(setpoint, minimum_temperature(), maximum_temperature());
    }

    config.filtration_schedule.count = min(
        filtration_config::max_entries(),
        config.filtration_schedule.count
    );

    for (auto& entry : filtration_schedule.entries) {
        entry.start_time = max(entry.start_time, 0);
        entry.duration = max(entry.start_time, 0);
    }

    // TODO: write to EEPROM
    config_ = config;
}

void logic_controller::control(tub_controls controls) noexcept
{
    if (_controls.circulation == pump_sped::off && controls.circulation != pump_speed::off) {
        status_change(notification_type::pump_activation);
        reset_timeout();
    }

    if (_controls.jets == pump_speed::off && controls.jets != pump_speed::off) {
        status_change(notification_type::jet_activation);
        reset_timeout();
    }

    if (controls == default_controls()) {
        clear_timeout();
    }

    controls_ = controls;
}

void logic_controller::subscribe(status_callback cb) noexcept
{
	status_change = move(cb);
}

void logic_controller::update()
{
    sensors->sample();
    check_timeout();
    commit_update(update_status(status_, config_, *sensors_, *relays_));
    set_relays();
}

void logic_controller::set_outputs()
{
	relays->activate_circulation_pump(state.logic & logics_state::require_flow);
    relays->high_speed(state.logic & logics_state::require_high_flow);
	relays->activate_heater(state.logic & logics_state::require_heat);
	relays->activate_jets(state.logic & logics_state::require_jets);
}

void logic_controller::commit_update(tub_status new_state)
{
    const auto& old_state = _status;

    auto new_device_flags = ~old_state.device & new_state.device;
    auto cleared_device_flags = old_state.device & ~new_state.device;

    if (new_device_flags & device_state::under_temperature) {
        notify(notification_type:heat_requested);
    }

    if (cleared_device_flags & device_state::under_temperature) {
        notify(notification_type::ready);
    }

    auto new_logic_flags = ~old_state.device & new_state.device;
    if (new_logic_flags & logic_state::heat_required) {
        notify(notification_type::heat_supplied);
    }

    if (~previous.faults & current.faults) {
        notify(notification_type::fault);
    }

    if (new_device_flags & device_state::flow_pump) {
        new_state.since_flow_started = clock::now();
    }

    if (cleared_device_flags & device_state::flow_pump) {
        new_state.since_flow_stopped = clock::now();
    }

    _status = new_state;
}

void logic_controller::check_timeout() {
    // Reset controls when timeout elapses.
	if (controls() != default_controls() && until_shut_off(_state) == 0s) {
		status_change(notification_type::timeout);
        control({
            .circulation = pump_speed::off,
            .jets = pump_speed::off
        });
	}
}

void logic_controller::clear_timeout() noexcept
{
    _status.control_timeout = 0;
}

void logic_controller::reset_timeout() noexcept
{
    _status.control_timeout =
        duration_cast<seconds>(clock::now() + seconds(configuration().control_timeout)).count();
}

void logic_controller::notify(notification_type status)
{
    _status_change(status);
}
