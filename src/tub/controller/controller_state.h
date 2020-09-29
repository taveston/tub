#pragma once
#include <limits>
#include "state_flags.h"

namespace tub
{
	struct controller_input_state {
		// Temperature measured at the circulation pump inlet in degrees centigrade
		float intake_temperature;

		// Temperature measured at the heater outlet in millidegrees centigrade
		float heater_temperature;

		float temp_sensor_voltage;

		float overheat_sensor_voltage;

		input_flags flags;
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
		float target_temperature;
		device_faults faults;
		output_flags flags;
	};

	inline bool operator ==(const controller_input_state& a, const controller_input_state& b) {
		return (
			a.intake_temperature == b.intake_temperature &&
			a.heater_temperature == b.heater_temperature &&
			a.temp_sensor_voltage == b.temp_sensor_voltage &&
			a.overheat_sensor_voltage == b.overheat_sensor_voltage &&
			a.flags == b.flags
		);;
	}

	inline bool operator !=(const controller_input_state& a, const controller_input_state& b) 
	{
		return !(a == b);
	}

	inline bool operator ==(const controller_timer_state& a, const controller_timer_state& b) {
		return (
			a.until_timeout == b.until_timeout &&
 			a.since_flow_started == b.since_flow_started &&
			a.since_flow_stopped == b.since_flow_stopped &&
			a.since_heater_active == b.since_heater_active &&
			a.until_next_filtration_cycle == b.until_next_filtration_cycle &&
			a.next_cycle_duration == b.next_cycle_duration
		);
	}

	inline bool operator !=(const controller_timer_state& a, const controller_timer_state& b) 
	{
		return !(a == b);
	}

	inline bool operator ==(const controller_output_state& a, const controller_output_state& b) {
		return (
			a.target_temperature == b.target_temperature &&
			a.faults == b.faults &&
			a.flags == b.flags
		);
	}

	inline bool operator !=(const controller_output_state& a, const controller_output_state& b) 
	{
		return !(a == b);
	}
}
