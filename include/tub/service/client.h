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

        tub_config configure(tub_config config);

        tub_controls control(tub_controls controls);
	};
};
