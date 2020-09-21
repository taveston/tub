#pragma once
#include <limits>
#include "tub/utils/flags_enum.h"

namespace tub
{
	struct input_state_flags : utils::flags_enum<input_state_flags> {
		constexpr input_state_flags(underlying_type value) : flags_enum(value) { }
		constexpr input_state_flags() : flags_enum(0) { }
	};

	inline constexpr input_state_flags flow_detected(0x01);
	inline constexpr input_state_flags heater_active(0x02);
	inline constexpr input_state_flags jets_active(0x04);
	inline constexpr input_state_flags flow_active_normal(0x08);
	inline constexpr input_state_flags flow_active_rapid(0x10);
	inline constexpr input_state_flags flow_active = flow_active_normal | flow_active_rapid;
	inline constexpr input_state_flags sensors_ready(0x20);

	struct device_faults : utils::flags_enum<device_faults> {
		constexpr device_faults(underlying_type value) : flags_enum(value) { }
		constexpr device_faults() : flags_enum(0) { }
	};

	// No flow is detected some time after switching on the circulation pump, indicating that
	// circulation pump is not functioning or the flow switch is stuck open. The heater will
	// not activate in this state.
	inline constexpr device_faults no_flow_fault(0x01);

	// Flow is detected some time after the circulation pump was switched off, indicating that
	// the flow switch is stuck shut, or the circulation pump is running when it should not be.
	inline constexpr device_faults flow_switch_fault(0x02);

	// The temperature measured at the heating element has exceeded the maximum allowed value.
	// The heater will not activate in this state. This could happen if the ambient temperature
	// is very high, or if water is not flowing through the heater while it is switched on. The
	// flow switch should prevent this from happening unless both it and the circulation
	// pump have failed, or the heater is jammed on.
	inline constexpr device_faults overheat_fault(0x04);

	// The temperature measured at the heating element has significantly exceeded the maximum
	// allowed value. It is very likely the heater is jammed. This is an extremely serious
	// problem!
	inline constexpr device_faults critical_overheat_fault(0x08);

	struct output_flags : utils::flags_enum<output_flags> {
		constexpr output_flags(underlying_type value) : flags_enum(value) { }
		constexpr output_flags() : flags_enum(0) { }
	};

	inline constexpr output_flags activate_heater(0x01);
	inline constexpr output_flags activate_flow(0x02);
	inline constexpr output_flags activate_rapid_flow(0x04);
	inline constexpr output_flags activate_jets(0x08);
	inline constexpr output_flags under_temperature(0x10);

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

		inline friend bool operator==(tub_controls a, tub_controls b) {
			return a.flow == b.flow && a.jets == b.jets;
		}

		inline friend bool operator!=(tub_controls a, tub_controls b) {
			return !(a == b);
		}
	};

	struct filtration_schedule_entry {
		// The start time of day, in seconds since midnight.
		int start_time;

		// The filtration cycle duration, in seconds.
		int duration;
	};

	struct filtration_config {
		static constexpr int max_count = 4;

		filtration_schedule_entry entries[max_count];
		int count = 0;

		template <class ... T>
		constexpr filtration_config(T ... values)
			: entries{ values... }, count(sizeof...(T))
		{
		}
	};

	struct setpoint_config {
		static constexpr int max_count = 4;
		float entries[max_count];
		int count = 0;

		template <class ... T>
		constexpr setpoint_config(T ... values)
			: entries{ values... }, count(sizeof...(T))
		{
		}
	};

	// Represents the permanent unit settings. These are stored in EEPROM and re-loaded when the
	// controller starts.
	struct tub_config {
		// Manual activation timeout, in seconds.
		int control_timeout = 0;
		int current_setpoint = 0;
		setpoint_config setpoints;
		filtration_config filtration_schedule;
	};

	struct controller_input_state {
		// Temperature measured at the circulation pump inlet in degrees centigrade
		float intake_temperature = 0.0f;

		// Temperature measured at the heater outlet in millidegrees centigrade
		float heater_temperature = 0.0f;

		float temp_sensor_voltage = 0.0f;

		float overheat_sensor_voltage = 0.0f;

		input_state_flags flags;
	};

	struct controller_timer_state {
		static constexpr int none() { return std::numeric_limits<int>::max(); }

		// The amount of time remaining in seconds before the control settings are reverted.
		int until_timeout = none();

		// The amount of time in seconds since the flow pump was started.
		int since_flow_started = none();

		// The amount of time in seconds since the flow pump was stopped.
		int since_flow_stopped = none();

		// The amount of time in seconds since the heater was stopped.
		int since_heater_active = none();

		// The amount of time until the next filtration cycle starts. This will be negative while
		// the cycle is running.
		int until_next_filtration_cycle = none();

		// The duration of the next filtration cycle.
		int next_cycle_duration = 0;
	};

	struct controller_output_state {
		float target_temperature =  0.0f;

		device_faults faults;

		output_flags flags;
	};

	static constexpr tub_controls default_controls() {
		return {
			.flow = pump_speed::off,
			.jets = pump_speed::off
		};
	}

	static constexpr tub_config default_configuration() {
		return {
			.control_timeout = 30 * 60,
			.current_setpoint = 0,
			.setpoints = { 8.0f, 38.0f },
			.filtration_schedule = { }
		};
	}

	constexpr float minimum_temperature() { return 7.0f; }
	constexpr float maximum_temperature() { return 41.0f; }
	constexpr float overheat_temperature() { return 44.0f; }
	constexpr float critical_temperature() { return 46.0f; }

	// The number of seconds after activating the circulation pump before setting a no flow fault
	constexpr int flow_switch_close_delay() { return 10; }

	// The number of seconds after activating the circulation pump before setting a no flow fault
	constexpr int flow_switch_open_delay() { return 10; }

	// The flow pumps continue to run after the heater is switched off to normalise the heater temp
	constexpr int heater_cooldown_time() { return 30; }
}
