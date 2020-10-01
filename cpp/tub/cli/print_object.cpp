#include "print_object.h"
#include <initializer_list>
#include <cstdlib>
#include <cstdio>
#include <string_view>

#include <cmath>

using namespace std;
using namespace tub;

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
				printf("invalid pump speed\n");
				exit(EXIT_FAILURE);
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

    void print_input_flags(input_flags state) {
        print_flags(state, {
            { flow_active_normal, "flow_active_normal" },
            { flow_active_rapid, "flow_active_rapid" },
            { flow_detected, "flow_detected" },
            { heater_active, "heater_active" },
            { jets_active, "jets_active" },
            { sensors_ready, "sensors_ready" }
        });
    }

    void print_faults(device_faults state) {
        print_flags(state, {
            { critical_overheat_fault, "critical_overheat_fault" },
            { flow_switch_fault, "flow_switch_fault" },
            { no_flow_fault, "no_flow_fault" },
            { overheat_fault, "overheat_fault" },
        });
    }

    void print_output_flags(output_flags state) {
        print_flags(state, {
            { activate_heater, "activate_heater" },
            { activate_flow, "activate_flow" },
            { activate_rapid_flow, "activate_rapid_flow" },
            { activate_jets, "activate_jets," },
            { under_temperature, "under_temperature" },
            { filtration_cycle, "filtration_cycle" },
        });
    }

    void print_duration(int value)
    {
        if (value != controller_timer_state::none()) {
            printf("%i", value);
        }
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
}

int tub::cli::print_object(const controller_config& object, string_view filter)
{
	return ::print_object(object, filter, {
		{ "config.control_timeout", [](auto config){ printf("%i", config.control_timeout); } },
		{ "config.current_setpoint", [](auto config){ printf("%i", config.current_setpoint); }  },
		{ "config.setpoints", [](auto config){
			bool first = true;
			for (auto& entry : config.setpoints) {
				if (entry != 0.0f) {
					if (first) {
						printf("%.2f", entry);
						first = false;
					} else {
						printf(",%.2f", entry);
					}
				}
			}
		} },
		{ "config.filtration_schedule", [](auto config){
			bool first = true;
			for (auto& entry : config.filtration_schedule) {
				if (entry.duration != 0) {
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
			}
		} },
	});
}

int tub::cli::print_object(const user_controls& object, string_view filter)
{
	return ::print_object(object, filter, {
		{ "controls.flow", [](auto obj){ printf("%s", format_pump_speed(obj.flow)); } },
		{ "controls.jets", [](auto obj){ printf("%s", format_pump_speed(obj.jets)); }  }
	});
}

int tub::cli::print_object(const controller_input_state& object, string_view filter)
{
	return ::print_object(object, filter, {
		{ "input.intake_temperature", [](auto obj){ printf("%.2f", obj.intake_temperature); } },
		{ "input.heater_temperature", [](auto obj){ printf("%.2f", obj.heater_temperature); } },
		{ "input.temp_sensor_voltage", [](auto obj){ printf("%.3f", obj.temp_sensor_voltage); } },
		{ "input.overheat_sensor_voltage", [](auto obj){ printf("%.3f", obj.overheat_sensor_voltage); } },
		{ "input.flags", [](auto obj) { print_input_flags(obj.flags); } }
	});
}

int tub::cli::print_object(const controller_output_state& object, string_view filter)
{
	return ::print_object(object, filter, {
		{ "output.target_temperature", [](auto obj){ printf("%.2f", obj.target_temperature); } },
		{ "output.faults", [](auto obj){ print_faults(obj.faults); } },
		{ "output.flags", [](auto obj){ print_output_flags(obj.flags); } }
	});
}

int tub::cli::print_object(const controller_timer_state& object, string_view filter)
{
	return ::print_object(object, filter, {
		{ "status.until_timeout", [](auto obj){ print_duration(obj.until_timeout); } },
		{ "status.since_flow_started", [](auto obj){ print_duration(obj.since_flow_started); } },
		{ "status.since_flow_stopped", [](auto obj){ print_duration(obj.since_flow_stopped); } },
		{ "status.since_heater_active", [](auto obj){ print_duration(obj.since_heater_active); } },
		{ "status.until_next_filtration_cycle", [](auto obj){ print_duration(obj.until_next_filtration_cycle); } },
		{ "status.next_cycle_duration", [](auto obj){ printf("%i", obj.next_cycle_duration); } },
	});
}
