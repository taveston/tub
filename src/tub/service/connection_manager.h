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

		void update(controller& controller);

	private:
		void listen_for_connections();

		int listen_socket = 0;
		request_handler* handler;
		std::mutex sync;
		std::thread worker;
		std::exception_ptr fault;
		std::vector<session> sessions;
		bool quit;
	};
}
