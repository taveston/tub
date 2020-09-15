#pragma once
#include <chrono>
#include "tub/controller/constants.h"
#include "commands.h"

namespace tub::service
{
	class client {
	public:
		client();
		~client();

		void kill_server();
		void set_timeout(std::chrono::seconds timeout);
		void set_standby_setpoint(float degrees_celsius);
		void set_ready_setpoint(float degrees_celsius);
		void set_circulation_mode(circulation_mode mode);
		void set_heat_mode(heat_mode mode);
		void set_jet_mode(bool active);
		tub_status_data read_status();

	private:
		service_response_message send_message(const service_command_message& msg);

		int client_socket;
	};
};
