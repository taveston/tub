#pragma once
#include <mutex>
#include <optional>
#include "tub/hardware/unipi_device.h"
#include "tub/controller/logic_controller.h"
#include "tub/controller/relay_controller.h"
#include "tub/controller/tub_sensors.h"
#include "commands.h"

namespace tub::service
{
	class server {
	public:
		server();
		~server();

		void run();

	private:
		void listen();
		void update();

		service_response_message process_message(const service_command_message& message);

		unipi_device unipi = unipi_device();
		relay_controller relays = relay_controller(unipi);
		tub_sensors sensors = tub_sensors(unipi);
		logic_controller logic = logic_controller(relays, sensors, unipi);
		int listen_socket = 0;
		std::mutex sync;
		std::exception_ptr listener_fault; 
		bool quit = false;
	};
};
