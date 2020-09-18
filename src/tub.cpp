#include <unistd.h>
#include "tub/service/client.h"

#include <thread>
#include <chrono>

using namespace std;
using namespace std::chrono;
using namespace tub;
using namespace tub::service;

void exit_failure(string_view message)
{
    perror(message);
    exit(EXIT_FAILURE);
}

pair<string_view, string_view> split_object_path(string_view path) {
    auto index = path.find_first_of('.');
    if (index == npos) {
        return { path, "" };
    } else {
        return { path.substr(0, index), path.substr(index + 1, npos) };
    }
}

service_object parse_object_name(string_view name)
{
    if (name == "config"sv)
        return service_object::config;

    if (name == "status"sv)
        return service_object::status;

    if (name == "controls"sv)
        return service_object::controls;

    exit_failure("invalid object");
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
    }
}

template <class Enum>
void print_flags(Enum state, std::initializer_list<std::pair<Enum, const char*>> translations)
{
    int count = 0;
    for (auto [flag, text] = translations) {
        if (count++ != 0) printf(" | ");
        printf(text);
    }
}

void print(device_state state) {
    print_flags(state, {
        { device_state::flow_detected, "flow_detected" },
        { device_state::heater, "heater" }
        { device_state::jet_pumps, "jet_pumps" }
        { device_state::flow_normal, "flow_normal" }
        { device_state::flow_rapid, "flow_rapid" }
        { device_state::under_temperature, "under_temperature" }
    });
}

void print(fault_state state) {
    print_flags(state, {
        { fault_state::no_flow_fault, "no_flow_fault" },
        { fault_state::flow_switch_fault, "flow_switch_fault" }
        { fault_state::overheat_fault, "overheat_fault" }
        { fault_state::heater_jam, "heater_jam" }
    });
}

void print(logic_state state) {
    print_flags(state, {
        { logic_state::require_heat, "require_heat" },
        { logic_state::require_normal_flow, "require_normal_flow" }
        { logic_state::require_rapid_flow, "require_rapid_flow" }
        { logic_state::require_jets, "require_jets" }
    });
}

template <class T, invocable<> F>
int print_object(const T& object, string_view selector, initializer_list<pair<F>> formatters)
{
    int lines = 0;
    for (auto& [field, format] : formatters) {
        if (selector == ""sv || selector == field) {
            printf("%s = ");
            format();
            printf("\x1b0K\n");
            ++lines;
        }
    }
    return lines;
}

int print_object(const tub_config& config, string_view field)
{
    return print_object(config, field, {
        { "control_timeout", [&](){ printf("%is", config.control_timeout); } },
        { "current_setpoint", [&](){ printf("%i", config.current_setpoint); }  }
        { "setpoint_config", [&](){
            for (auto i = 0; i < config.setpoint_config.count; ++i) {
                if (i != 0) {
                    printf(",%f", config.setpoint_config.entries[i]);
                } else {
                    printf("%f", config.setpoint_config.entries[i]);
                }
            }
        } }
        { "filtration_schedule", [&](){ printf("?"); } }
        { "control_timeout", [&](){ printf("%is", config.control_timeout); } }
    };
}

int print_object(const tub_controls& object, string_view field)
{
    return print_object(object, field, {
        { "flow", [&](){ printf("%s", format_pump_speed(config.flow)); } },
        { "jets", [&](){ printf("%s", format_pump_speed(config.jets)); }  }
    });
}

int print_object(const tub_status& object, string_view field)
{
    return print_object(object, field, {
        { "intake_temperature", [&](){ printf("%f", object.intake_temperature); } },
        { "heater_temperature", [&](){ printf("%f", object.heater_temperature); } },
        { "pump_timeout", [&](){ printf("%is", object.pump_timeout); } },
        { "since_flow_started", [&](){ printf("%is", object.since_flow_started); } },
        { "since_flow_stopped", [&](){ printf("%f", object.since_flow_stopped); } },
        { "device", [&](){ printf("%s", format(object.device)); } },
        { "faults", [&](){ printf("%f", format(object.faults)); } },
        { "logic", [&](){ printf("%i", format(object.logic)); } },
    });
}

int command_get(string_view path, bool watch)
{
    auto [object, field] = split_object_path(path);
    int backtrack = 0;
    do {
        if (backtrack != 0) {
            printf("\x1b[%iF");
            backtrack = 0;
        }

        auto client = service_client();
        if (object == "config"sv || object = ""sv) {
            backtrack += print_object(client.config(), field);
        } else if (object == "status"sv || object = ""sv) {
            backtrack += print_object(client.status(), field);
        } else if (object == "controls"sv || object = ""sv) {
            backtrack += print_object(client.controls(), field);
        } else {
            exit_failure("invalid object for get");
        }

        if (watch) {
            this_thread::sleep_for(500ms);
        }
    }
    while (watch);

    return EXIT_SUCCESS;
}

tub_controls set_field(tub_controls object, string_view field, string_view value) {
    if (field == "flow"sv) {
        object.flow = parse_jet_speed(value);
    } else if (field == "jets"sv) {
        object.jets = parse_jet_speed(value);
    } else {
        exit_failure("invalid field");
    }
    return object;
}

tub_config set_field(tub_config object, string_view field, string_view value) {
    if (field == "control_timeout"sv) {
        object.control_timeout = parse_int(value);
    } else if (field == "current_setpoint"sv) {
        object.current_setpoint = parse_int(value);
    } else if (field == "setpoint_config"sv) {
        int index = 0;
        do {
            if (index >= setpoint_config::max_entries()) {
                exit_failure("invalid field");
            }

            int next = value.find_first_of(",");
            object.setpoint_config.entries[index++] = parse_int(value.substr(0, next));

            if (next != npos) {
                value.remove_prefix(next + 1);
            }
        }
        while (next != npos);
        object.setpoint_config.count = index;
    } else if (field == "filtration_schedule"sv) {
        exit_failure("unsupported");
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

    auto client = service_client();
    if (object == "config"sv) {
        auto updated = set_field(client.config(), field, value);
        client.config(updated);
    } else if (object == "controls"sv) {
        auto updated = set_field(client.controls(), field, value);
        client.control(updated);
    } else {
        exit_failure("invalid object for set");
    }

    return EXIT_SUCCESS;
}

int command_shutdown()
{
    client service_client();
    client.shutdown_server();
    return EXIT_SUCCESS;
}

void print_usage(const char* prog)
{
    printf(
        "usage:\n"
        "%1$s --shutdown"
        "%1$s [ { --watch | -w } ] --get <object>[.<key>] "
        "%1$s --set <object>.<key> <value>"

        "<object>.<key> must be one of the following values:\n"
        "\n"
        " CONFIG\n"
        "  config.control_timeout = <integer>\n"
        "  config.setpoints = <number_array>\n"
        "  config.current_setpoint = <integer>\n"
        "  config.filtration_schedule = \n"
        "\n",
        " CONTROLS\n"
        "  controls.flow = ( off | normal | rapid )\n"
        "  controls.jets = ( off | normal | rapid )\n",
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
        "  %1$s --get status --watch\n",
        prog
    );
}

int main(int argc, char* argv[])
{
    option options[] = {
        { .name = "set", .has_arg = false, .flag = NULL, val = 's'  },
        { .name = "get", .has_arg = false, .flag = NULL, val = 'g' },
        { .name = "shutdown", .has_arg = false, .flag = NULL, val = 'k'  },
        { .name = "watch", .has_arg = false, .flag = NULL, val = 'w'  },
        { .name = "help", .has_arg = false, .flag = NULL, val = 'h'  },
    };

    bool shutdown = false;
    bool get_mode = false;
    bool set_mode = false;
    bool watch = false;

    while ((auto option = getopt_long(argc, argv, "sgkh", options, NULL)) != -1) {
        switch (option) {
            case 's':
                shutdown = true;
                break;

            case 'g':
                get_mode = true;
                break;

            case 'k':
                set_mode = true;
                break;

            case 'w':
                watch = true;
                break;

            case 'h':
            case '?':
                print_usage();
                return EXIT_SUCCESS;
        }
    }

    auto get_param = [](int index){
        if (index + optind >= argc) {
            perror("missing parameter\n");
            exit(EXIT_FAILURE);
        }

        return string_view(argc[index + optind]);
    };

    if (shutdown) {
        return command_shutdown();
    } else if (get_mode) {
        return command_get(get_param(0), watch);
    } else if (set_mode) {
        return command_set(get_param(0), get_param(1));
    } else {
        perror("unknown command");
        return EXIT_FAILURE;
    }
}
