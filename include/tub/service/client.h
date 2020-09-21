#pragma once
#include <chrono>
#include "tub/state.h"

namespace tub::service
{
	class client {
	public:
		void shutdown_server();

        tub_config configuration();
        tub_controls controls();
		controller_input_state inputs();
		controller_output_state outputs();
		controller_timer_state timers();

        tub_config configure(tub_config config);
        tub_controls control(tub_controls controls);
	};
};
