#pragma once
#include <vector>
#include <mutex>
#include <thread>
#include <exception>

#include "message.h"
#include "request_handler.h"
#include "session.h"

namespace tub::service
{
	class connection_manager {
	public:
		connection_manager(request_handler& handler, const char* socket = socket_name());
		~connection_manager();

		void update_state(controller& controller);

	private:
		void dispatch_loop();

		std::mutex sync;
		std::thread worker;
		std::exception_ptr fault;
		std::vector<session> sessions;
		int listen_socket = 0;
        int wake_event = 0;
		request_handler* handler;
		bool quit = false;
	};
}
