#pragma once
#include "tub/utils/fixed_vector.h"

namespace tub {
	struct filtration_schedule_entry {
		// The start time of day, in seconds since midnight.
		int start_time = 0;

		// The filtration cycle duration, in seconds.
		int duration = 0;
	};

	using filtration_config = utils::fixed_vector<filtration_schedule_entry, 4>;
    using setpoint_config = utils::fixed_vector<float, 4>;

	// Represents the permanent unit settings. These are stored in EEPROM and re-loaded when the
	// controller starts.
	struct controller_config {
		// Manual activation timeout, in seconds.
		int control_timeout = 0;
		int current_setpoint = 0;
		setpoint_config setpoints;
		filtration_config filtration_schedule;
	};

	filtration_config sanitise_filtration_config(filtration_config schedule);

	const filtration_schedule_entry* next_filtration_job(
            const filtration_schedule_entry* first,
            const filtration_schedule_entry* last,
            int& seconds_until_due);
}
