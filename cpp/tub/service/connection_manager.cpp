#include "connection_manager.h"
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/eventfd.h>
#include <poll.h>
#include <unistd.h>
#include <syslog.h>
#include <cstdlib>
#include <cstring>

using namespace std;
using namespace tub;
using namespace tub::service;

connection_manager::connection_manager(request_handler& handler, const char* socket)
	: handler(&handler), quit(false)
{
    listen_socket = ::socket(AF_UNIX, SOCK_STREAM, 0);
    if (listen_socket < 0) {
        throw runtime_error("socket create error");
    }

	sockaddr_un name = {};
	name.sun_family = AF_UNIX;
	strncpy(name.sun_path, socket_name(), sizeof(name.sun_path) - 1);

    if (::bind(listen_socket, reinterpret_cast<sockaddr*>(&name), sizeof(name)) < 0) {
        throw runtime_error("socket bind error");
    }

    if (::listen(listen_socket, 25) != 0) {
        throw runtime_error("socket listen error");
    }

    wake_event = ::eventfd(0, 0);
	worker = thread([this]() { dispatch_loop(); });
}

connection_manager::~connection_manager()
{
	auto lock = unique_lock(sync);
	quit = true;
	lock.unlock();

    wake_dispatcher();
	close(listen_socket);
	unlink(socket_name());
	worker.join();
    close(wake_event);
}

void connection_manager::update_state(controller& controller)
{
	lock_guard guard(sync);

	if (fault) {
        rethrow_exception(fault);
        fault = {};
	}

    bool ready_to_transmit = false;
	for (auto& session : sessions) {
        ready_to_transmit |= session.update_state(controller);
	}

    if (ready_to_transmit) {
        wake_dispatcher();
    }
}

void connection_manager::wake_dispatcher()
{
    int64_t value = 1;
    ::write(wake_event, &value, sizeof(value));
}

void connection_manager::dispatch_loop()
{
    constexpr int wake_index = 0;
    constexpr int listen_index = 1;
    constexpr int session_offset = 2;

    try {
        unique_lock guard(sync);

        vector<::pollfd> descriptors(session_offset);
        descriptors[wake_index] = { wake_event, POLLIN };
        descriptors[listen_index] = { listen_socket, POLLIN };

        while (!quit) {
            guard.unlock();

            if (poll(descriptors.data(), descriptors.size(), -1) < 0) {
                throw runtime_error("poll error");
            }

            if (descriptors[wake_index].revents & POLLIN) {
                int64_t value;
                ::read(wake_event, &value, sizeof(value));
            }

            if (descriptors[listen_index].revents & POLLIN) {
                auto client_socket = accept(listen_socket, NULL, NULL);
                if (client_socket < 0) {
                    syslog(LOG_ERR, "connection_manager: failed to accept connection (errno = %i)", errno);
                    throw runtime_error("socket error");
                }

	        syslog(LOG_INFO, "connection_manager: incomming connection");
                guard.lock();
                sessions.emplace_back(connection(client_socket));
                descriptors.push_back({ client_socket, POLLIN });
                guard.unlock();
            }

            for (size_t i = 0; i < sessions.size(); ++i) {
                auto& descriptor = descriptors[i + session_offset];

                try {
                    if (descriptor.revents & (POLLIN | POLLHUP)) {
                        sessions[i].receive(*handler);
                    }

                    sessions[i].transmit();
                }
                catch (connection_error&) {
                    syslog(LOG_ERR, "connection_manager: session terminated");

                    guard.lock();
                    sessions.erase(sessions.begin() + i);
                    descriptors.erase(descriptors.begin() + i + session_offset);
                    guard.unlock();
                }
            }

            guard.lock();
        }
    }
    catch (...) {
        syslog(LOG_ERR, "connection_manager: worker terminating due to exception");
        lock_guard guard(sync);
        fault = current_exception();
    }
}
