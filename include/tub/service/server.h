#pragma once
#include <mutex>
#include <optional>
#include "tub/hardware/unipi_device.h"
#include "tub/controller.h"
#include "tub/relays.h"
#include "tub/sensors.h"
#include "message.h"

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

		hardware::unipi_device unipi;
		tub::relays relays = tub::relays(unipi);
		tub::sensors sensors = tub::sensors(unipi);
		tub::controller logic = tub::controller(relays, sensors);
		int listen_socket = 0;
		std::mutex sync;
		std::exception_ptr listener_fault;
		bool quit = false;
	};
};
