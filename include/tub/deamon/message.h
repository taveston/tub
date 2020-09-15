#pragma once

namespace tub
{
	static const char* deamon_socket_name = "\0run/tub/socket";

	enum class deamon_command : int {
		kill_deamon = 1,

		read_status,
		set_timeout,
		set_standby_setpoint,
		set_ready_setpoint,

		set_circulation_mode,
		set_heat_mode,
		set_jet_pumps,
		set_light_mode
	};

	struct deamon_status_message {
		long long time_remaining = 0;

		float current_setpoint = 0;

		int heater_active = 0;
		int circulation_active = 0;
		int high_speed_active = 0;
		int jet_pumps_active = 0;
		int lights_active = 0;

		float water_temperature = 0;
		int flow_detected = 0;
	};
}
