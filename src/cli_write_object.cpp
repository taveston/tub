#include "tub/cli.h"
#include "tub/service/client.h"
#include <cstdlib>
#include <charconv>
#include <regex>

using namespace tub;
using namespace tub::cli;
using namespace std;

namespace {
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

    setpoint_config parse_setpoints(string_view value)
    {
        setpoint_config setpoints;

        size_t next;
        do {
            next = value.find_first_of(",");
            setpoints.push_back(parse_float(value.substr(0, next)));

            if (next != string_view::npos) {
                value.remove_prefix(next + 1);
            }
        }
        while (next != string_view::npos);

        return setpoints;
    }

    filtration_config parse_filtration_schedule(string_view value)
    {
	static regex re(R""((\d+)@(\d{1,2}):(\d{2})(,)?)"");
        filtration_config config;

	auto first = value.data();
	auto last = first + value.size();
	cmatch match;

	while (regex_search(first, last, match, re, regex_constants::match_continuous)) {
		int length_value = parse_int(string_view(match[1].first, match[1].length()));
		int hour_value = parse_int(string_view(match[2].first, match[2].length()));
		int minute_value = parse_int(string_view(match[3].first, match[3].length()));
		bool more = match[4].matched;

		config.push_back({
		    .start_time = (hour_value * 60 * 60) + (minute_value * 60),
		    .duration = length_value * 60
		});

		if (!more && match[0].second != value.data() + value.size()) {
		    exit_failure("invalid filtration config (expected ',')");
		}

		first = match[0].second;
	}

	/*
        cmatch matches;
        while (!value.empty()) {
		printf("parse %*s\n", value.size(), value.data());
		if (!regex_match(value.data(), value.data() + value.size(), matches, filtration_schedule_regex)) {
		    exit_failure("invalid filtration config (expected 'MM@HH:MM)");
		}

		int length_value = parse_int(string_view(matches[1].first, matches[1].length()));
		int hour_value = parse_int(string_view(matches[2].first, matches[2].length()));
		int minute_value = parse_int(string_view(matches[3].first, matches[3].length()));
		bool more = matches[4].matched;

		config.push_back({
		    .start_time = (hour_value * 60 * 60) + (minute_value * 60),
		    .duration = length_value * 60
		});

		value.remove_prefix(matches.length());

		if (!more && !value.empty()) {
                    exit_failure("invalid filtration config (expected ',')");
		}
	}*/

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
}

int tub::cli::write_object(const command_set& cmd)
{
    auto client = tub::service::client();
    if (cmd.object == "config"sv) {
        auto updated = set_field(client.configuration(), cmd.field, cmd.value);
        auto result = client.configure(updated);
        tub::cli::print_object(result);
    } else if (cmd.object == "controls"sv) {
        auto updated = set_field(client.controls(), cmd.field, cmd.value);
        auto result = client.control(updated);
        tub::cli::print_object(result);
    } else {
        exit_failure("invalid object for set");
    }

    return EXIT_SUCCESS;
}
