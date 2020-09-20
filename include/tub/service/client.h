#pragma once
#include <chrono>
#include "tub/controller/state.h"

namespace tub::service
{
	class client {
	public:
		void shutdown_server();

        tub_config configuration();

        tub_status status();

        tub_controls controls();

        void configure(tub_config config);

        void control(tub_controls controls);
	};
};
