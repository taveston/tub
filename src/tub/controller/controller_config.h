#pragma once
#include "tub/utils/fixed_vector.h"

namespace tub {
	struct filtration_schedule_entry {
		// The start time of day, in seconds since midnight.
		int start_time = 0;

		// The filtration cycle duration, in seconds.
		int duration = 0;
	};

	struct filtration_config {
		static inline constexpr int max_filtration_entries = 4;
		filtration_schedule_entry entries[max_filtration_entries];
	};

	struct setpoint_list {
		static inline constexpr int max_setpoints = 4;
		float entries[max_setpoints];
	};

	// Represents the permanent unit settings. These are stored in EEPROM and re-loaded when the
	// controller starts.
	struct controller_config {
		// Manual activation timeout, in seconds.
		int control_timeout = 0;
		int current_setpoint = 0;
		setpoint_list setpoints = {};
		filtration_config filtration_schedule = {};
	};

	/*
	inline bool operator==(const controller_config& a, const controller_config& b)
	{
		return
			a.control_timeout == b.control_timeout &&
			a.current_setpoint == b.current_setpoint &&
			a.setpoints == b.setpoints &&
			a.filtration_schedule == b.filtration_schedule;
	}

	inline bool operator!=(const controller_config& a, const controller_config& b)
	{
		return !(a == b);
	}
	*/

	void sanitise_filtration_config(
            const filtration_schedule_entry* first,
            const filtration_schedule_entry* last);

	const filtration_schedule_entry* next_filtration_job(
            const filtration_schedule_entry* first,
            const filtration_schedule_entry* last,
            int& seconds_until_due);

}
