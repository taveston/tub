#pragma once
#include <variant>
#include "tub/controller/controller_state.h"
#include "tub/controller/user_controls.h"
#include "tub/controller/controller_config.h"
#include "connection.h"

namespace tub::service
{
	class client {
	public:
		using any_object = std::variant<
			controller_config,
			user_controls,
			controller_input_state,
			controller_output_state,
			controller_timer_state
		>;

		client(int recieve_timeout = 0);
		~client();

		void shutdown_server();

        controller_config configure(const controller_config& config);
        user_controls control(const user_controls& controls);

        controller_config configuration();
        user_controls controls();
		controller_input_state inputs();
		controller_output_state outputs();
		controller_timer_state timers();

		void send_query(object_type objects);
		any_object recieve();

	private:
		service::connection connection;
	};
};
