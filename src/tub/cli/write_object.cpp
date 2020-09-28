#include "tub/cli/write_object.h"
#include "tub/cli/print_object.h"
#include "tub/service/client.h"

#include <algorithm>
#include <cstdlib>
#include <optional>
#include <charconv>
#include <regex>
#include <type_traits>

using namespace tub;
using namespace tub::cli;
using namespace std;

namespace {
	[[noreturn]] void exit_failure(const char* message) {
		perror(message);
		exit(EXIT_FAILURE);
	}

    pump_speed parse_pump_speed(string_view value)
    {
        if (value == "off"sv || value == "0"sv) {
            return pump_speed::off;
        }

        if (value == "normal"sv || value == "on"sv || value == "1"sv) {
            return pump_speed::normal;
        }

        if (value == "rapid"sv || value == "2"sv) {
            return pump_speed::rapid;
        }

        exit_failure("invalid pump speed");
    }

    int parse_int(string_view value)
    {
        int parsed = 0;
        auto result = from_chars(value.data(), value.data() + value.size(), parsed);
        if (result.ec == errc::invalid_argument) {
            exit_failure("invalid integer");
        }
        return parsed;
    }

    float parse_float(string_view value)
    {
        constexpr size_t buffer_length = 1024;
        char buffer[buffer_length];
        buffer[value.copy(buffer, buffer_length - 1)] = '\0';

        char* end;
        float result = strtof(buffer, &end);
        if (buffer == end) {
            exit_failure("invalid number");
        }
        return result;
    }

    setpoint_list parse_setpoints(string_view value)
    {
		static regex re(R""((\d+(?:\.\d+)?)(,)?)"");

		const char* first = value.data();
		const char* last = first + value.size();
		cmatch match;

		setpoint_list setpoints = {};
		int i = 0;

		while (regex_search(first, last, match, re, regex_constants::match_continuous)) {
			float value = parse_float(string_view(match[1].first, match[1].length()));
			bool more = match[2].matched;

            setpoints.entries[i++] = value;

			if (!more && match[0].second != last) {
				exit_failure("invalid setpoint list (expected ',')");
			}

			last = match[0].second;
		}

        return setpoints;
    }

    filtration_config parse_filtration_schedule(string_view value)
    {
		static regex re(R""((\d+)@(\d{1,2}):(\d{2})(,)?)"");
		const char* first = value.data();
		const char* last = first + value.size();

		cmatch match;

		filtration_config config = { };
		int i = 0;

		while (regex_search(first, last, match, re, regex_constants::match_continuous)) {
			int length_value = parse_int(string_view(match[1].first, match[1].length()));
			int hour_value = parse_int(string_view(match[2].first, match[2].length()));
			int minute_value = parse_int(string_view(match[3].first, match[3].length()));
			bool more = match[4].matched;

			if (!more && match[0].second != last) {
				exit_failure("invalid filtration config (expected ',')");
			}

			config.entries[i++] = {
				.start_time = (hour_value * 60 * 60) + (minute_value * 60),
				.duration = length_value * 60
			};

			first = match[0].second;
		}

        return config;
    }

    user_controls set_field(user_controls object, string_view field, string_view value) {
        if (field == "flow"sv) {
            object.flow = parse_pump_speed(value);
        } else if (field == "jets"sv) {
            object.jets = parse_pump_speed(value);
        } else {
            exit_failure("invalid field");
        }
        return object;
    }

    controller_config set_field(controller_config object, string_view field, string_view value)
    {
        if (field == "control_timeout"sv) {
            object.control_timeout = parse_int(value);
        } else if (field == "current_setpoint"sv) {
            object.current_setpoint = parse_int(value);
        } else if (field == "setpoints"sv) {
            object.setpoints = parse_setpoints(value);
        } else if (field == "filtration_schedule"sv) {
            object.filtration_schedule = parse_filtration_schedule(value);
        } else if (field == "control_timeout"sv) {
            object.control_timeout = parse_int(value);
        } else {
            exit_failure("invalid field");
        }
        return object;
    }

    template <class GetFn, class SetFn>
    void do_write_object(
            const command_set* first,
            const command_set* last,
            string_view object_name,
            GetFn&& fetch,
            SetFn&& store)
    {
		using result_type = invoke_result_t<GetFn>;
        optional<result_type> value;

        for (auto next = first; next != last; ++next) {
            auto& cmd = *next;

            if (cmd.object == object_name) {
                if (!value) {
                    value = fetch();
                }

                value = set_field(*value, cmd.field, cmd.value);
            }
        }

        if (value) {
            result_type result = store(*value);
            tub::cli::print_object(result);
        }
    }
}

void tub::cli::write_object(const command_set* first, const command_set* last)
{
	if (first == last) {
		return;
	}

    if (any_of(first, last, [](auto& cmd) {
            return cmd.object != "config"sv && cmd.object != "controls"sv; }
    )) {
        exit_failure("invalid object for set");
    }

    auto client = tub::service::client();

    do_write_object(
			first, last, "config"sv,
            [&client]() { return client.configuration(); },
            [&client](const auto& value) { return client.configure(value); });

    do_write_object(
			first, last, "controls"sv,
            [&client]() { return client.controls(); },
            [&client](const auto& value) { return client.control(value); });
}
