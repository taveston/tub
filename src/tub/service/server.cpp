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
	struct socket_write_error : std::runtime_error {
		socket_write_error() : std::runtime_error("socket write error")
		{
		}
	};

	class client_session {
	public:
		client_session(int socket)
			: socket(socket)
		{
		}

		~client_session()
		{
			if (socket) {
				close(socket);
			}
		}

		void write_response(service_result_code code)
		{
			write<service_response_message>({ code, service_object::none });
		}

		void write_response(controller_config body)
		{
			write_response(service_object::config, body);
		}

		void write_response(user_controls body)
		{
			write_response(service_object::controls, body);
		}

		void write_response(controller_input_state body)
		{
			write_response(service_object::input, body);
		}

		void write_response(controller_timer_state body)
		{
			write_response(service_object::timers, body);
		}

		void write_response(controller_output_state body)
		{
			write_response(service_object::outputs, body);
		}

		service_command_message read_request_header()
		{
			return read<service_command_message>();
		}

		controller_config read_config()
		{
			return read<controller_config>();
		}

		user_controls read_controls()
		{
			return read<user_controls>();
		}

	private:
		template<class T>
		T read()
		{
			T value;
			read(socket, &value, sizeof(T));
			return value;
		}

		template<class T>
		void write(const T& value)
		{
			int result = send(socket, &value, sizeof(T), MSG_NOSIGNAL);
			if (result == -1) {
				throw socket_write_error();
			}
		}

		template <class T>
		void write_response(service_object body_type, const T& body)
		{
			write<service_response_message>({ service_result_code::ok, body_type });
			write(body);
		}

		int socket;
	};

	void process_command(client_session& session, controller& logic, const service_command_message& header)
	{
		switch (header.command) {
			case service_command::shutdown:
				syslog(LOG_INFO, "processing command: shutdown");
				session.write_response(service_result_code::ok);
				break;

			case service_command::read:
				syslog(LOG_INFO, "processing command: read");
				switch (message.object) {
					case service_object::config:
						session.write_response(logic.configuration());
						break;

					case service_object::controls:
						session.write_response(logic.controls());
						break;

					case service_object::input:
						session.write_response(logic.inputs());
						break;

					case service_object::output:
						session.write_response(logic.outputs());
						break;

					case service_object::timers:
						session.write_response(logic.timers());
						break;

					default:
						session.write_response(service_result_code::bad_param);
						break;
				}

			case service_command::write:
				syslog(LOG_INFO, "processing command: write");
				switch (message.object) {
					case service_object::config:
						syslog(LOG_NOTICE, "configuration change");
						logic.configure(session.read_config());
						session.write_response(logic.configuration());
						break;

					case service_object::controls:
						syslog(LOG_NOTICE, "control state change");
						logic.control(session.read_config());
						session.write_response(logic.controls());
						break;

					default:
						session.write_response(service_result_code::bad_param);
						break;
				}

			default:
				syslog(LOG_INFO, "unknown command ignored");
				session.write_response(service_result_code::bad_param);
				break;
		};
	}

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

            auto client_socket = accept(listen_socket, NULL, NULL);
            if (client_socket < 0) {
                syslog(LOG_ERR, "failed to accept connection (errno = %i)", errno);
                throw runtime_error("socket error");
            }

			syslog(LOG_INFO, "incoming connection");
			auto session = client_session(client_socket);
			process_command(session, session.read_command());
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
