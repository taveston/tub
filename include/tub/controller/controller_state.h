#pragma once
#include <limits>
#include "state_flags.h"

namespace tub
{
	struct controller_input_state {
		// Temperature measured at the circulation pump inlet in degrees centigrade
		float intake_temperature = 0.0f;

		// Temperature measured at the heater outlet in millidegrees centigrade
		float heater_temperature = 0.0f;

		float temp_sensor_voltage = 0.0f;

		float overheat_sensor_voltage = 0.0f;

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
		float target_temperature =  0.0f;
		device_faults faults;
		output_flags flags;
	};
}
