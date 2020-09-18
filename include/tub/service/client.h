#pragma once
#include <chrono>
#include "tub/controller/constants.h"
#include "commands.h"

namespace tub::service
{
	class client {
	public:
		void shutdown_server();

        tub_config configuration();

        tub_status status();

        tub_control controls();

        void configure(tub_config config);

        void control(tub_controls controls);
	};
};
