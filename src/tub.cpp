#include <unistd.h>
#include <getopt.h>

#include <algorithm>
#include <charconv>
#include <string_view>
#include <thread>

#include "tub/service/client.h"

using namespace std;
using namespace tub;
using namespace tub::service;

[[noreturn]] void exit_failure(const char* message)
{
    perror(message);
    exit(EXIT_FAILURE);
}

pair<string_view, string_view> split_object_path(string_view path) {
    auto index = path.find_first_of('.');
    if (index == string_view::npos) {
        return { path, "" };
    } else {
        return { path.substr(0, index), path.substr(index + 1, string_view::npos) };
    }
}

const char* format_pump_speed(pump_speed speed)
{
    switch (speed) {
        case pump_speed::off:
            return "off";

        case pump_speed::normal:
            return "normal";

        case pump_speed::rapid:
            return "rapid";

		default:
			exit_failure("invalid pump speed");
    }
}

template <class Enum>
void print_flags(Enum state, std::initializer_list<std::pair<Enum, const char*>> translations)
{
    int count = 0;
    for (auto [flag, text] : translations) {
		if (state & flag) {
			if (count++ != 0) {
				printf(" | %s", text);
			} else {
				printf("%s", text);
			}
		}
    }
}

void print(input_flags state) {
    print_flags(state, {
        { flow_active_normal, "flow_active_normal" },
        { flow_active_rapid, "flow_active_rapid" },
        { flow_detected, "flow_detected" },
        { heater_active, "heater_active" },
        { jets_active, "jets_active" },
        { sensors_ready, "sensors_ready" }
    });
}

void print(device_faults state) {
    print_flags(state, {
        { critical_overheat_fault, "critical_overheat_fault" },
        { flow_switch_fault, "flow_switch_fault" },
        { no_flow_fault, "no_flow_fault" },
        { overheat_fault, "overheat_fault" },
    });
}

void print(output_flags state) {
    print_flags(state, {
		{ activate_heater, "activate_heater" },
		{ activate_flow, "activate_flow" },
		{ activate_rapid_flow, "activate_rapid_flow" },
		{ activate_jets, "activate_jets," },
		{ under_temperature, "under_temperature" },
		{ filtration_cycle, "filtration_cycle" },
    });
}

template <class T>
int print_object(const T& object, string_view selector, initializer_list<pair<const char*, void(*)(const T&)>> formatters)
{
    int lines = 0;
    for (auto& [field, format] : formatters) {
        if (selector.empty() || selector == field) {
            printf("%s = ", field);
            format(object);
            printf("\x1b[0K\n");
            ++lines;
        }
    }
    return lines;
}

int print_config(const controller_config& config, string_view field = "")
{
    return print_object(config, field, {
        { "config.control_timeout", [](auto config){ printf("%i", config.control_timeout); } },
        { "config.current_setpoint", [](auto config){ printf("%i", config.current_setpoint); }  },
        { "config.setpoints", [](auto config){
            bool first = true;
            for (auto& entry : config.setpoints) {
                if (first) {
                    printf("%.2f", entry);
                    first = false;
                } else {
                    printf(",%.2f", entry);
                }
            }
        } },
        { "config.filtration_schedule", [](auto config){
            bool first = true;
            for (auto& entry : config.filtration_schedule) {
                if (first) {
                    printf("(%i,%i)", entry.start_time, entry.duration);
                    first = false;
                } else {
                    printf(",(%i,%i)", entry.start_time, entry.duration);
                }
            }
        } },
	});
}

int print_controls(const user_controls& object, string_view field = "")
{
    return print_object(object, field, {
        { "controls.flow", [](auto obj){ printf("%s", format_pump_speed(obj.flow)); } },
        { "controls.jets", [](auto obj){ printf("%s", format_pump_speed(obj.jets)); }  }
    });
}

int print_input(const controller_input_state& object, string_view field = "")
{
    return print_object(object, field, {
        { "input.intake_temperature", [](auto obj){ printf("%.2f", obj.intake_temperature); } },
        { "input.heater_temperature", [](auto obj){ printf("%.2f", obj.heater_temperature); } },
        { "input.temp_sensor_voltage", [](auto obj){ printf("%.2f", obj.temp_sensor_voltage); } },
        { "input.overheat_sensor_voltage", [](auto obj){ printf("%.2f", obj.overheat_sensor_voltage); } },
		{ "input.flags", [](auto obj) { print(obj.flags); } }
	});
}

int print_output(const controller_output_state& object, string_view field = "")
{
    return print_object(object, field, {
        { "output.target_temperature", [](auto obj){ printf("%.2f", obj.target_temperature); } },
        { "output.faults", [](auto obj){ print(obj.faults); } },
        { "output.flags", [](auto obj){ print(obj.flags); } }
	});
}

void print_duration(int value)
{
	if (value != controller_timer_state::none()) {
		printf("%i", value);
	}
}

int print_timers(const controller_timer_state& object, string_view field = "")
{
    return print_object(object, field, {
        { "status.until_timeout", [](auto obj){ print_duration(obj.until_timeout); } },
        { "status.since_flow_started", [](auto obj){ print_duration(obj.since_flow_started); } },
        { "status.since_flow_stopped", [](auto obj){ print_duration(obj.since_flow_stopped); } },
        { "status.since_heater_active", [](auto obj){ print_duration(obj.since_heater_active); } },
        { "status.until_next_filtration_cycle", [](auto obj){ print_duration(obj.until_next_filtration_cycle); } },
        { "status.next_cycle_duration", [](auto obj){ printf("%i", obj.next_cycle_duration); } },
	});
}

int command_get(string_view path, bool watch)
{
	const string_view valid_paths[] = {
		""sv,
		"config"sv,
		"controls"sv,
		"input"sv,
		"output"sv,
		"timers"sv
	};

	if (find(begin(valid_paths), end(valid_paths), path) == end(valid_paths)) {
		exit_failure("invalid get path");
    }

    auto [object, field] = split_object_path(path);
    int backtrack = 0;
    do {
        if (backtrack != 0) {
            printf("\x1b[%iF", backtrack);
            backtrack = 0;
        }

        auto service_client = client();
        if (path == "config"sv || path.empty()) {
            backtrack += print_config(service_client.configuration(), field);
        }

		if (path == "controls"sv || path.empty()) {
            backtrack += print_controls(service_client.controls(), field);
        }

		if (path == "input"sv || path.empty()) {
			backtrack += print_input(service_client.inputs(), field);
		}

		if (path == "output"sv || path.empty()) {
			backtrack += print_output(service_client.outputs(), field);
		}

		if (path == "timers"sv || path.empty()) {
			backtrack += print_timers(service_client.timers(), field);
		}

        if (watch) {
            this_thread::sleep_for(500ms);
        }
    }
    while (watch);

    return EXIT_SUCCESS;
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


filtration_schedule_entry parse_filtration_schedule_entry(string_view value, size_t& next)
{
    if (value.empty() || value.front() != '(') {
        exit_failure("invalid filtration config");
    }
    value.remove_prefix(1);

    next = value.find_first_of(",");
    if (next == string_view::npos) {
		exit_failure("invalid filtration config");
    }

    auto time = parse_int(value.substr(0, next));

    value.remove_prefix(next + 1);
    next = value.find_first_of(")");
    if (next == string_view::npos) {
		exit_failure("invalid filtration config");
    }

    auto duration = parse_int(value.substr(0, next++));
    return {
        .start_time = time,
        .duration = duration,
    };
}

filtration_config parse_filtration_schedule(string_view value)
{
	filtration_config config;
	size_t next;
	do {
        auto entry = parse_filtration_schedule_entry(value, next);
        config.push_back(entry);
        value.remove_prefix(next + 1);
		next = value.find_first_of(",");

		if (next != string_view::npos) {
			value.remove_prefix(next + 1);
		}
	}
	while (next != string_view::npos);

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

int command_set(string_view path, string_view value)
{
    auto [object, field] = split_object_path(path);

    auto service_client = client();
    if (object == "config"sv) {
        auto updated = set_field(service_client.configuration(), field, value);
        auto result = service_client.configure(updated);
		print_config(result);
    } else if (object == "controls"sv) {
        auto updated = set_field(service_client.controls(), field, value);
		auto result = service_client.control(updated);
		print_controls(result);
    } else {
        exit_failure("invalid object for set");
    }

    return EXIT_SUCCESS;
}

int command_shutdown()
{
    client service_client;
    service_client.shutdown_server();
    return EXIT_SUCCESS;
}

void print_usage(const char* prog)
{
    printf(
        "usage:\n"
        "  %1$s { --kill | -k }\n"
        "  %1$s { { --watch | -w } | { --get | -g } } <object>[.<key>]\n"
        "  %1$s { --set | -s } <object>.<key> <value>\n"
	"\n"
        "<object>.<key> must be one of the following values:\n"
        "\n"
        " CONFIG\n"
        "  config.control_timeout = <integer>\n"
        "  config.setpoints = <number_array>\n"
        "  config.current_setpoint = <integer>\n"
        "  config.filtration_schedule = \n"
        "\n"
        " CONTROLS\n"
        "  controls.flow = ( off | normal | rapid )\n"
        "  controls.jets = ( off | normal | rapid )\n"
        "\n"
        " STATUS\n"
        "  status.intake_temperature\n"
		"  status.heater_temperature\n"
        "  status.pump_timeout\n"
        "  status.since_flow_started\n"
        "  status.since_flow_stopped\n"
        "  status.device\n"
        "  status.faults\n"
        "  status.logic\n"
        "\n"
        " <number_array>    A comma separated list, e.g. 1,2,3\n"
        "\n"
        "Examples:\n"
        "  %1$s --set config.setpoints 7,38\n"
        "  %1$s --set config.current_setpoint 0\n"
        "  %1$s --get status --watch\n"
	"\n",
        prog
    );
}

int main(int argc, char* argv[])
{
    option options[] = {
        { .name = "set", .has_arg = false, .flag = NULL, .val = 's'  },
        { .name = "get", .has_arg = false, .flag = NULL, .val = 'g' },
        { .name = "kill", .has_arg = false, .flag = NULL, .val = 'k'  },
        { .name = "watch", .has_arg = false, .flag = NULL, .val = 'w'  },
        { .name = "help", .has_arg = false, .flag = NULL, .val = 'h'  },
    };

    bool shutdown = false;
    bool get_mode = false;
    bool set_mode = false;
    bool watch = false;

    int option;
    while ((option = getopt_long(argc, argv, "sgkwh", options, NULL)) != -1) {
        switch (option) {
            case 'k':
                shutdown = true;
                break;

            case 'g':
                get_mode = true;
                break;

            case 's':
                set_mode = true;
                break;

            case 'w':
                watch = true;
                get_mode = true;
                break;

            case 'h':
                print_usage(argv[0]);
                return EXIT_FAILURE;

            case '?':
                print_usage(argv[0]);
                return EXIT_SUCCESS;
        }
    }

    auto get_param = [argc, argv](int index){
        if (index + optind >= argc) {
            perror("missing parameter\n");
            exit(EXIT_FAILURE);
        }

        return string_view(argv[index + optind]);
    };

    if (shutdown) {
        return command_shutdown();
    } else if (get_mode) {
	string_view field = "";
	if (optind < argc) {
		field = get_param(0);
	}
        return command_get(field, watch);
    } else if (set_mode) {
        return command_set(get_param(0), get_param(1));
    } else {
        perror("unknown command");
        return EXIT_FAILURE;
    }
}
