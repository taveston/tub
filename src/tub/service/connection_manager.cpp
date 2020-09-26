#include "connection_manager.h"
#include <sys/socket.h>
#include <cstdlib>
#include <unistd.h>
#include <syslog.h>

using namespace std;
using namespace tub;
using namespace tub::service;

connection_manager::connection_manager(request_handler& handler, const char* socket)
	: handler(&handler), quit(false)
{
    listen_socket = socket(AF_UNIX, SOCK_STREAM, 0);
    if (listen_socket < 0) {
        throw runtime_error("socket create error");
    }

    sockaddr_un address = { 0 };
    address.sun_family = AF_UNIX;
    strcpy(address.sun_path, socket);

    if (::bind(listen_socket, reinterpret_cast<sockaddr*>(&address), sizeof(address)) < 0) {
        throw runtime_error("socket bind error");
    }

    if (::listen(listen_socket, 25) != 0) {
        throw runtime_error("socket listen error");
    }

	worker = thread([this]() { listen_for_connections() });
}

connection_manager::~connection_manager()
{
	auto lock = unique_lock(sync);
	quit = true;
	lock.unlock();

	close(listen_socket);
	unlink(socket_name())
	worker.join();

	for (auto& session : sessions) {
		session.close();
	}
}

void connection_manager::update(controller& controller)
{
	auto lock = unique_lock(sync);

	if (fault) {
        rethrow_exception(fault);
	}

	for (auto& session : sessions) {
		if (!session.active()) {
			session.close();
		} else {
			session.update(controller);
		}
	}

	// clean up closed sessions
	sessions.erase_if([](auto& session){ return !session.active(); });
}

void connection_manager::listen_for_connections()
{
    syslog(LOG_DEBUG, "connection_manager: starting listener thread");
    try {
        auto lock = unique_lock(sync);
        while (!quit) {
            lock.unlock();

            syslog(LOG_DEBUG, "connection_manager: listening for client requests");

            auto client_socket = accept(listen_socket, NULL, NULL);
            if (client_socket < 0) {
                syslog(LOG_ERR, "connection_manager: failed to accept connection (errno = %i)", errno);
                throw runtime_error("socket error");
            }

			syslog(LOG_INFO, "connection_manager: incoming connection");

            lock.lock();
			sessions.push_back(session(connection(client_socket), handler));
        }
    }
    catch (...) {
        auto guard = lock_guard(sync);
        fault = current_exception();
        quit = true;
    }

    syslog(LOG_DEBUG, "connection_manager: listener thread terminating");
}
