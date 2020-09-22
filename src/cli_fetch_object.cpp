#include "tub/cli.h"
#include "tub/service/client.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <string_view>
#include <thread>

using namespace std;
using namespace tub;
using namespace tub::cli;

namespace {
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
    void print_flags(Enum state, initializer_list<pair<Enum, const char*>> translations)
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
                    auto duration_minutes = entry.duration / 60;
                    auto start_minute = entry.start_time / 60;
                    auto hour = start_minute / 60;
                    auto minute = start_minute % 60;

                    if (first) {
                        printf("%i@%02i:%02i", duration_minutes, hour, minute);
                        first = false;
                    } else {
                        printf(",%i@%02i:%02i", duration_minutes, hour, minute);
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
}

int tub::cli::fetch_object(const command_get& cmd, bool watch)
{
    const string_view valid_objects[] = {
        ""sv,
        "config"sv,
        "controls"sv,
        "input"sv,
        "output"sv,
        "timers"sv
    };

    if (find(begin(valid_objects), end(valid_objects), cmd.object) == end(valid_objects)) {
        exit_failure("invalid object for get");
    }

    int backtrack = 0;
    do {
        if (backtrack != 0) {
            printf("\x1b[%iF", backtrack);
            backtrack = 0;
        }

        auto service_client = tub::service::client();
        if (cmd.object == "config"sv || cmd.object.empty()) {
            backtrack += print_config(service_client.configuration(), cmd.field);
        }

        if (cmd.object == "controls"sv || cmd.object.empty()) {
            backtrack += print_controls(service_client.controls(), cmd.field);
        }

        if (cmd.object == "input"sv || cmd.object.empty()) {
            backtrack += print_input(service_client.inputs(), cmd.field);
        }

        if (cmd.object == "output"sv || cmd.object.empty()) {
            backtrack += print_output(service_client.outputs(), cmd.field);
        }

        if (cmd.object == "timers"sv || cmd.object.empty()) {
            backtrack += print_timers(service_client.timers(), cmd.field);
        }

        if (watch) {
            this_thread::sleep_for(500ms);
        }
    }
    while (watch);

    return EXIT_SUCCESS;
}

void tub::cli::print_object(const controller_config& object)
{
	print_config(object);
}

void tub::cli::print_object(const user_controls& object)
{
	print_controls(object);
}
