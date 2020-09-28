#pragma once
#include <mutex>
#include <condition_variable>

#include "tub/hardware/unipi.h"
#include "tub/controller/controller.h"
#include "tub/controller/relays.h"
#include "tub/controller/sensors.h"
#include "tub/controller/config_storage.h"

#include "connection_manager.h"
#include "request_handler.h"

namespace tub::service
{
	class server final : request_handler {
	public:
		server();
		~server();

		void run();

	private:
		void shutdown() override;
		void configure(const controller_config& config) override;
		void control(const user_controls& controls) override;
        void request_update() override;

        std::mutex sync;
        std::condition_variable wake;
		hardware::unipi unipi;
		tub::unipi_config_storage storage;
		tub::relays relays;
		tub::sensors sensors;
		tub::controller logic;
		service::connection_manager connections;
        bool update_pending = false;
        bool quit = false;
	};
};
