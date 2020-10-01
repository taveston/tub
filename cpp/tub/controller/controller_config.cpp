#include "controller_config.h"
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


void tub::sanitise_filtration_config(
        filtration_schedule_entry* first,
        filtration_schedule_entry* last)
{
    // clamp inputs to sensible values
    for (auto entry = first; entry != last; ++entry) {
        if (entry->duration == 0) {
            entry->start_time = 0;
        } else {
            entry->start_time = clamp(entry->start_time, 0, 60 * 60 * 24);
            entry->duration = clamp(entry->duration, 1 * 60, 60 * 60);
        }
    }

    // partition the list so that blank entries are at the back
    last = partition(first, last, [](const auto& entry){
        return entry.duration != 0;
    });

    // sort remaining entries by time
    sort(first, last, [](const auto& a, const auto& b) {
        return a.start_time < b.start_time;
    });

    // merge any overlaping entries
    auto next = first;
    while (next != last) {
        next = adjacent_find(next, last, [](const auto& a, const auto& b) {
            return a.start_time + a.duration >= b.start_time;
        });

        if (next != last) {
            *(next + 1) = merge_overlaping_entries(*next, *(next + 1));

            // remove the deleted entry
            next->duration = 0;
            next->start_time = 0;
			rotate(next, next + 1, last--);
        }
    }
}

const filtration_schedule_entry* tub::next_filtration_job(
        const filtration_schedule_entry* first,
        const filtration_schedule_entry* last,
        int& seconds_until_due)
{
    // remove blank entries
    while (last != first && (last - 1)->duration == 0) {
        --last;
    }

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
