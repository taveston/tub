#pragma once
#include "user_controls.h"
#include "controller_config.h"

namespace tub {
	constexpr float minimum_temperature() { return 7.0f; }

	constexpr float maximum_temperature() { return 41.0f; }

	constexpr float overheat_temperature() { return 44.0f; }

	constexpr float critical_temperature() { return 46.0f; }

	// The number of seconds after activating the circulation pump before setting a no flow fault
	constexpr int flow_switch_close_delay() { return 10; }

	// The number of seconds after activating the circulation pump before setting a no flow fault
	constexpr int flow_switch_open_delay() { return 10; }

	// The flow pumps continue to run after the heater is switched off to normalise the heater temp
	constexpr int heater_cooldown_time() { return 30; }

	static constexpr user_controls default_controls() {
		return {
			.flow = pump_speed::off,
			.jets = pump_speed::off
		};
	}

	static constexpr controller_config default_configuration() {
		return {
			.control_timeout = 30 * 60,
			.current_setpoint = 0,
			.setpoints = { 8.0f, 38.0f },
			.filtration_schedule = { }
		};
	}
}
