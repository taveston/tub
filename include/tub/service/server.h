#pragma once
#include <mutex>
#include <optional>
#include "tub/hardware/unipi.h"
#include "tub/controller/controller.h"
#include "tub/controller/relays.h"
#include "tub/controller/sensors.h"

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

		hardware::unipi unipi;
		tub::unipi_config_storage storage;
		tub::relays relays;
		tub::sensors sensors;
		tub::controller logic;
		int listen_socket = 0;
		std::mutex sync;
		std::exception_ptr listener_fault;
		bool quit = false;
	};
};
