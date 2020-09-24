#include "tub/controller_config.h"
#include <algorithm>
#include <chrono>

using namespace tub;
using namespace std;
using namespace std::chrono;

namespace {
    // remove any overlaps
    filtration_schedule_entry merge_overlaping_entries(
            const filtration_schedule_entry& a,
            const filtration_schedule_entry& b)
    {
        return {
            .start_time = a.start_time,
            .duration = (b.start_time + b.duration) - a.start_time
        };
    }

	int seconds_since_midnight()
	{
		// this is rather horrible
		time_t now = system_clock::to_time_t(system_clock::now());
		tm now_tm = *localtime(&now);
		return (now_tm.tm_hour * 60 * 60) + (now_tm.tm_min * 60) + now_tm.tm_sec;
	}
}

filtration_config tub::sanitise_filtration_config(filtration_config schedule)
{
    // clamp inputs to sensible values
    for (auto& entry : schedule) {
        entry.start_time = clamp(entry.start_time, 0, 60 * 60 * 24);
        entry.duration = clamp(entry.duration, 1 * 60, 60 * 60);
    }

    // sort by time
    sort(schedule.begin(), schedule.end(), [](const auto& a, const auto& b) {
        return a.start_time < b.start_time;
    });

    // remove any overlaping entries
    auto next = schedule.begin();
    while (next != schedule.end()) {
        next = adjacent_find(next, schedule.end(), [](const auto& a, const auto& b) {
            return a.start_time == b.start_time || a.start_time + a.duration > b.start_time;
        });

        if (next != schedule.end()) {
            *(next + 1) = merge_overlaping_entries(*next, *(next + 1));
			rotate(next, next + 1, schedule.end());
            schedule.pop_back();
        }
    }

	return schedule;
}

const filtration_schedule_entry* tub::next_filtration_job(
        const filtration_schedule_entry* first,
        const filtration_schedule_entry* last,
        int& seconds_until_due)
{
    if (first == last) {
        return nullptr;
    }

	auto time_of_day = seconds_since_midnight();
	auto entry = find_if(first, last, [=](const auto& entry) { return entry.start_time > time_of_day; });
    if (entry == last) {
        entry = first;
    }

    seconds_until_due = entry->start_time - time_of_day;
    if (seconds_until_due < 0) {
        seconds_until_due += 24 * 60 * 60;
    }

    return entry;
}
