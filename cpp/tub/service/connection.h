#pragma once
#include <stdexcept>

#include "tub/service/messages.h"
#include "tub/controller/user_controls.h"
#include "tub/controller/controller_config.h"
#include "tub/controller/controller_state.h"

namespace tub::service {
	struct connection_error : std::runtime_error {
		connection_error() : std::runtime_error("socket write error")
		{
		}
	};

	class connection {
	public:
		explicit connection(int socket = 0);
		~connection();

		connection(const connection&) = delete;
		connection& operator=(const connection&) = delete;

		connection(connection&&);
		connection& operator=(connection&&);

		void transmit_response(result_code code, object_type object = no_object);
		void transmit_request(service_command command, object_type object = no_object);

		void transmit_object(const controller_config& body);
		void transmit_object(const user_controls& body);
		void transmit_object(const controller_input_state& body);
		void transmit_object(const controller_timer_state& body);
		void transmit_object(const controller_output_state& body);

		request_message receive_request();
		response_message receive_response();
		controller_input_state receive_inputs();
		controller_output_state receive_outputs();
		controller_timer_state receive_timers();
		controller_config receive_config();
		user_controls receive_controls();

		void close();

	private:
		int socket;
	};
}
