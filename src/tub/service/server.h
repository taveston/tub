#pragma once
#include "tub/hardware/unipi.h"
#include "tub/controller/controller.h"
#include "tub/controller/relays.h"
#include "tub/controller/sensors.h"
#include "tub/controller/config_storage.h"

#include "session.h"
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
		void request_update(session& session) override;

		hardware::unipi unipi;
		tub::unipi_config_storage storage;
		tub::relays relays;
		tub::sensors sensors;
		tub::controller logic;
		service::connection_manager connections;
	};
};
