#pragma once
#include <algorithm>
#include <iterator>
#include "tub/utils/fixed_vector.h"

namespace tub {
    inline constexpr int max_setpoints = 4;
    inline constexpr int max_filtration_entries = 4;

	struct filtration_schedule_entry {
		// The start time of day, in seconds since midnight.
		int start_time;

		// The filtration cycle duration, in seconds.
		int duration;
	};

	// Represents the permanent unit settings. These are stored in EEPROM and re-loaded when the
	// controller starts.
	struct controller_config {
		// Manual activation timeout, in seconds.
		int control_timeout;
		int current_setpoint;
		float setpoints[max_setpoints];
		filtration_schedule_entry filtration_schedule[max_filtration_entries];
	};

	inline bool operator==(const filtration_schedule_entry& a, const filtration_schedule_entry& b)
	{
		return a.start_time == b.start_time && a.duration == b.duration;
	}

	inline bool operator!=(const filtration_schedule_entry& a, const filtration_schedule_entry& b)
	{
		return !(a == b);
	}

	inline bool operator==(const controller_config& a, const controller_config& b)
	{
        using std::begin, std::end, std::equal;
        return (
            a.control_timeout == b.control_timeout &&
            a.current_setpoint == b.current_setpoint &&
            equal(
                begin(a.setpoints), end(a.setpoints),
                begin(b.setpoints), end(b.setpoints)
            ) &&
            equal(
                begin(a.filtration_schedule), end(a.filtration_schedule),
                begin(b.filtration_schedule), end(b.filtration_schedule)
            )
        );
	}

	inline bool operator!=(const controller_config& a, const controller_config& b)
	{
		return !(a == b);
	}

	void sanitise_filtration_config(
            filtration_schedule_entry* first,
            filtration_schedule_entry* last);

	const filtration_schedule_entry* next_filtration_job(
            const filtration_schedule_entry* first,
            const filtration_schedule_entry* last,
            int& seconds_until_due);

}
