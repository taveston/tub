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

namespace {
    const char* format_notification(notification_type type)
    {
        switch (type) {
            case notification_type::fault:
                return "controller: fault";

            case notification_type::heat_requested:
                return "controller: heat requested";

            case notification_type::heat_supplied:
                return "controller: heat supplied";

            case notification_type::ready:
                return "controller: ready";

            case notification_type::timeout:
                return "controller: timeout";

            case notification_type::pump_activation:
                return "controller: pump activiated";

            case notification_type::jet_activation:
                return "controller: jets activiated";

            default:
                return nullptr;
        }
    }
}

server::server()
	: storage(unipi), relays(unipi), sensors(unipi), logic(relays, sensors, storage)
{
    logic.subscribe([](notification_type type) {
        const char* msg = format_notification(type);
        if (msg) {
            syslog(LOG_NOTICE, "%s", msg);
        } else {
            syslog(LOG_NOTICE, "controller: notification type %i", static_cast<int>(type));
        }
    });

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
	// always try to shut everything down on exit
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
            syslog(LOG_INFO, "processing command: read");
            switch (message.object) {
                case service_object::config:
                    return { logic.configuration() };

                case service_object::controls:
                    return { logic.controls() };

				case service_object::input:
                    return { logic.inputs() };

				case service_object::output:
                    return { logic.outputs() };

				case service_object::timers:
                    return { logic.timers() };

                default:
                    return { service_result_code::bad_param };
            }

        case service_command::write:
            syslog(LOG_INFO, "processing command: write");
            switch (message.object) {
                case service_object::config:
		    syslog(LOG_NOTICE, "configuration change");
                    logic.configure(message.data.config);
                    return { logic.configuration() };

                case service_object::controls:
		    syslog(LOG_NOTICE, "control state change");
                    logic.control(message.data.controls);
                    return { logic.controls() };

                default:
                    return { service_result_code::bad_param };
            }

        default:
            syslog(LOG_INFO, "unknown command ignored");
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

        syslog(LOG_DEBUG, "exiting control loop");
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
    syslog(LOG_DEBUG, "starting listener thread");
    try {
        auto lock = unique_lock(sync);
        while (!quit) {
            lock.unlock();

            syslog(LOG_DEBUG, "listening for client requests");
            auto client = accept(listen_socket, NULL, NULL);
            if (client < 0) {
                syslog(LOG_ERR, "failed to accept connection (errno = %i)", errno);
                throw runtime_error("socket error");
            }

            try {
                syslog(LOG_INFO, "incoming connection");

                service_command_message message;
                if (read(client, &message, sizeof(message)) == sizeof(message)) {
                    lock.lock();
                    auto response = process_message(message);
                    lock.unlock();
                    syslog(LOG_DEBUG, "sending response message");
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

    syslog(LOG_DEBUG, "listener thread terminating");
}

void server::update()
{
    unipi.sync_inputs();
    logic.update();
    unipi.sync_outputs();
}
