#include "tub/service/server.h"

#include <stdexcept>
#include <thread>
#include <chrono>

#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <syslog.h>
#include <errno.h>

using namespace tub;
using namespace tub::service;
using namespace std;
using namespace std::chrono;

server::server()
{
	// could probably use a datagram procol instead as the messages are tiny and fixed size
	listen_socket = socket(AF_UNIX, SOCK_STREAM, 0);
	if (listen_socket < 0) {
		throw runtime_error("socket create error");
	}

	sockaddr_un address = { 0 };
	address.sun_family = AF_UNIX;
	strcpy(address.sun_path, socket_name());

	if (bind(listen_socket, reinterpret_cast<sockaddr*>(&address), sizeof(address)) < 0) {
		throw runtime_error("socket bind error");
	}

	if (::listen(listen_socket, 25) != 0) {
		throw runtime_error("socket listen error");
	}

	atexit([]() { unlink(socket_name()); });
}

server::~server()
{
	relays.activate_heater(false);
	relays.activate_circulation_pump(false);
	relays.activate_high_speed(false);
	relays.activate_jets(false);
	relays.activate_lights(false);

	close(listen_socket);
	unlink(socket_name());
}

service_response_message server::process_message(const service_command_message& message)
{
	switch (message.command) {
        case service_command::shutdown:
            syslog(LOG_INFO, "processing command: shutdown");
			quit = true;
            return { service_result_code::ok };

        case service_command::read:
            switch (message.object) {
                case service_object::config:
                    return { logic.configuration() };

                case service_object::status:
                    return { logic.status() };

		case service_object::controls:
                    return { logic.controls() };

                default:
                    return { service_result_code::bad_param };
            }
        case service_command::write:
            switch (message.object) {
                case service_object::config:
			logic.configure(message.data.config);
                    return { logic.configuration() };

		case service_object::controls:
			logic.control(message.data.controls);
                    return { logic.controls() };

                default:
                    return { service_result_code::bad_param };
            }

        default:
            return { service_result_code::bad_param };
    };
}

void server::run()
{
	auto listener = thread([this]() { listen(); });
	try {
		using clock = chrono::high_resolution_clock;

		auto next_iteration = clock::now();
		auto lock = unique_lock(sync);
		while (!quit) {
			lock.unlock();
			this_thread::sleep_until(next_iteration);
			next_iteration = clock::now() + 200ms;
			lock.lock();
			update();
		}
	}
	catch (...) {
		auto guard = unique_lock(sync);
		quit = true;
		guard.unlock();
		listener.join();
		throw;
	}

	listener.join();

	if (listener_fault) {
		rethrow_exception(listener_fault);
	}
}

void server::listen()
{
	try {
		auto lock = unique_lock(sync);
		while (!quit) {
			lock.unlock();
			auto client = accept(listen_socket, NULL, NULL);
			if (client < 0) {
				syslog(LOG_ERR, "failed to accept connection (errno = %i)", errno);
				throw runtime_error("socket error");
			}

			try {
				service_command_message message;
				if (read(client, &message, sizeof(message)) == sizeof(message)) {
					lock.lock();
					auto response = process_message(message);
					lock.unlock();
					write(client, &response, sizeof(response));
				}
			} catch (...) {
				close(client);
				throw;
			}
			close(client);
			lock.lock();
		}
	}
	catch (...) {
		auto guard = lock_guard(sync);
		listener_fault = current_exception();
		quit = true;
	}
}

void server::update()
{
    unipi.sync_inputs();
    logic.update();
	unipi.sync_outputs();
}
