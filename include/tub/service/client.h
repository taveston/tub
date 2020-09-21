#pragma once
#include <chrono>
#include "tub/controller/state.h"

namespace tub::service
{
	class client {
	public:
		void shutdown_server();

        tub_config configuration();
        tub_controls controls();
		controler_input_state inputs();
		controler_output_state outputs();
		controler_timer_state timers();

        tub_config configure(tub_config config);
        tub_controls control(tub_controls controls);
	};
};
