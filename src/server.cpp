#include "tub/service/server.h"

#include <stdexcept>
#include <thread>
#include <chrono>

#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>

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

	if (listen(listen_socket, 5) != 0) {
		throw runtime_error("socket listen error");
	}

	atexit([]() { unlink(tub::service::socket_name()); });
}

server::~server()
{
	close(listen_socket);
	unlink(socket_name());
}

void server::run()
{
	auto worker = thread([this]() { update_loop(); });
	auto lock = unique_lock(sync);
	try {
		while (!quit) {
			lock.unlock();
			auto client = accept(listen_socket, NULL, NULL);
			if (client < 0) {
				throw runtime_error("socket error");
			}

			try {
				service_command_message message;
				if (read(client, &message, sizeof(message)) == sizeof(message)) {
					auto response = process_message(message);
					write(client, &response, sizeof(response));
				}
			} catch (...) {
				close(client);
				throw;
			}

			lock.lock();
		}
	}
	catch (...) {
		lock.lock();
		quit = true;
		lock.unlock();
		worker.join();
		throw;
	}

	lock.unlock();
	worker.join();
}

service_response_message server::process_message(const service_command_message& message)
{
	auto lock = lock_guard(sync);

	switch (message.command) {
		case service_command::kill_service:
			quit = true;
			return service_response_message(service_result_code::ok);

		case service_command::set_timeout:
		case service_command::set_standby_setpoint:
		case service_command::set_ready_setpoint:
			return service_response_message(service_result_code::error);

		case service_command::set_circulation_mode: {
			auto mode = static_cast<circulation_mode>(message.value);

			if (mode != circulation_mode::off &&
				mode != circulation_mode::slow &&
				mode != circulation_mode::fast)
			{
				return service_response_message(service_result_code::bad_param);
			}

			logic.set_circulation_mode(mode);
			return service_response_message(service_result_code::ok);
		}

		case service_command::set_heat_mode: {
			auto mode = static_cast<heat_mode>(message.value);
			if (mode != heat_mode::standby && mode != heat_mode::ready) {
				return service_response_message(service_result_code::bad_param);
			}
			logic.set_heat_mode(mode);

			return service_response_message(service_result_code::ok);
		}

		case service_command::set_jet_mode:
			logic.set_jets_active(message.value != 0);
			return service_response_message(service_result_code::ok);

		case service_command::read_status:
			tub_status_data status;
			status.intake_temperature = static_cast<int16_t>(sensors.temperature() * 1000);
			status.heater_temperature = 0;
			status.timeout_remaining = static_cast<uint16_t>(
				duration_cast<seconds>(logic.time_remaining().value_or(0s)).count());
			status.flags =
				(sensors.flow_detected() ? status_flags::flow_switch : 0) |
				(relays.heater_active() ? status_flags::heater : 0) |
				(relays.jets_active() ? status_flags::jet_pumps : 0) |
				(relays.circulation_active() ? status_flags::circulation_pump : 0) |
				(relays.high_speed_active() ? status_flags::high_speed : 0);

			return service_response_message(service_result_code::ok, status);

		default:
			return service_response_message(service_result_code::error);
	}
}

void server::update_loop()
{
	using clock = chrono::high_resolution_clock;

	auto next_iteration = clock::now();
	auto lock = unique_lock(sync);
	while (!quit) {
		lock.unlock();
		this_thread::sleep_until(next_iteration);
		next_iteration = clock::now() + 200ms;
		lock.lock();

		logic.update();
		sensors.update();
		unipi.sync();
	}

	relays.activate_heater(false);
	relays.activate_circulation_pump(false);
	relays.activate_high_speed(false);
	relays.activate_jets(false);
	relays.activate_lights(false);
}
