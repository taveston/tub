#pragma one
#include <stdexcept>

#include "tub/service/message.h"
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
		explicit connection(int socket = 0)
		~connection();

		connection(const session&) = delete;
		connection& operator=(const session&) = delete;

		connection(session&&);
		connection& operator=(session&&);

		void transmit(service_result_code code);
		void transmit(service_command command, object_type object = object_type::none);

		void transmit(const object_type_list& objects);
		void transmit(const controller_config& body);
		void transmit(const user_controls& body);
		void transmit(const controller_input_state& body);
		void transmit(const controller_timer_state& body);
		void transmit(const controller_output_state& body);

		request_header receive_request();
		response_header receive_response();
		controller_input_state receive_inputs();
		controller_output_state receive_outputs();
		controller_timer_state receive_timers();
		controller_config receive_config();
		user_controls receive_controls();
		object_type_list recieve_object_type_list();

		void close();

	private:
		int socket;
	};
}
