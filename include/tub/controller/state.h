#pragma once

namespace tub
{
    enum device_state : int {
        none = 0x00,

		// Indicates that the flow switch is closed and water is flowing into the heater.
		flow_detected = 0x01,

		// Indicates that the heater has been activated.
		heater = 0x02,

		// Indicates that the jet pumps have been activated.
		jet_pumps = 0x04,

		// Indicates that the circulation pump is running at low speed.
		flow_normal = 0x08,

		// Indicates that the circulation pump is running at high speed.
		flow_rapid = 0x10,

        flow_pump = flow_normal | flow_rapid,

        under_temperature = 0x20,
    };

    enum fault_state : int {
        none = 0x00,

        // No flow is detected some time after switching on the circulation pump, indicating that
        // circulation pump is not functioning or the flow switch is stuck open. The heater will
        // not activate in this state.
        no_flow_fault = 0x01,

        // Flow is detected some time after the circulation pump was switched off, indicating that
        // the flow switch is stuck shut, or the circulation pump is running when it should not be.
        flow_switch_fault = 0x02,

        // The temperature measured at the heating element has exceeded the maximum allowed value.
        // The heater will not activate in this state. This could happen if the ambient temperature
        // is very high, or if water is not flowing through the heater while it is switched on. The
        // flow switch should prevent this from happening unless both it and the circulation
        // pump have failed, or the heater is jammed on.
        overheat_fault = 0x04,

        // The temperature measured at the heating element has significantly exceeded the maximum
        // allowed value. It is very likely the heater is jammed. This is an extremely serious
        // problem and power should be shut off immediately!
        heater_jam = 0x08,
    };

    enum logic_state : int {
        none = 0x00,
        require_heat = 0x01,
        require_normal_flow = 0x02,
        require_rapid_flow = 0x04,
        require_flow = require_normal_flow | require_rapid_flow,
        require_jets = 0x05
	};

    enum class notification_type : int {
        // A fault has occurred and can be read from the status mask.
        fault,

        // The control system is requesting heat.
        heat_requested,

        // The heater has been activated.
        heat_supplied,

        // The unit has reached its set point temperature.
        ready,

        // The manual activation time out period has elapsed.
        timeout,

        // The primary pump has been manually activated.
        pump_activation,

        // The jet pumps have been manually activated.
        jet_activation,
    };

    enum class pump_speed : int {
        off,
        normal,
        rapid
    };

    // Represents the manual activation state, analogous to the switches on the topside control
    // panel.
    struct tub_controls {
        pump_speed flow;
        pump_speed jets;
    };

    struct filtration_schedule_entry {
        // The start time of day, in seconds since midnight.
        int start_time;

        // The filtration cycle duration, in seconds.
        int duration;
    };

    struct filtration_schedule {
        static constexpr int max_entries() { return 4; }

        filtration_schedule_entry entry[max_count()];
        int count = 0;
    };

    struct setpoint_config {
        static constexpr int max_entries() { return 4; }

        float entries[max_count()];
        int count = 0;
    };

    // Represents the permanent unit settings. These are stored in EEPROM and re-loaded when the
    // controller starts.
    struct tub_config {
        // Manual activation timeout, in seconds.
        int control_timeout;
        filtration_config filtration_schedule;
        setpoint_config setpoints;
        int current_setpoint = 0;
    };

    // Encapsulates the current state of the unit and control logic.
    struct tub_status {
		// Temperature measured at the circulation pump inlet in degrees centigrade
		float intake_temperature = 0.0f;

		// Temperature measured at the heater outlet in millidegrees centigrade
		float heater_temperature = 0.0f;

		// The amount of time remaining in seconds before the control settings are reverted.
        int pump_timeout = 0;

        // The amount of time in seconds since the flow pump was started.
        int since_flow_started = 0;

        // The amount of time in seconds since the flow pump was stopped.
        int since_flow_stopped = 0;

        device_state device = device_state::none;
        fault_state faults = fault_state::none;
        logic_state logic = logic_state::none;

	};

    struct tub_notification {
        notification_code code;
    };

    static constexpr tub_controls default_controls() {
        return {
            .flow = pump_speed::off,
            .jets = pump_speed::off
        };
    }

    static constexpr tub_status default_configuration() {
        using namespace std::chrono;
        return {
            .command_timeout = 30min,
            .current_setpoint = 0,
            .setpoint_count = 2,
            .setpoints = { 8.0f, 38.0f }
        };
    }

	constexpr float minimum_temperature() { return 7.0f; }
	constexpr float maximum_temperature() { return 41.0f; }
    constexpr float overheat_temperature() { return 44.0f; }
    constexpr float critical_temperature() { return 47.0f; }

    // The number of seconds after activating the circulation pump before setting a no flow fault
    constexpr int flow_switch_close_delay() { return 10; }

    // The number of seconds after activating the circulation pump before setting a no flow fault
    constexpr int flow_switch_open_delay() { return 10; }
}
