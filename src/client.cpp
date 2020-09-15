#include "tub/service/client.h"

#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>

#include <stdexcept>

using namespace std;

tub::service::client::client()
{
	client_socket = socket(AF_UNIX, SOCK_STREAM, 0);
	if (client_socket < 0) {
		throw runtime_error("error opening socket");
	}

	sockaddr_un address;
	address.sun_family = AF_UNIX;

	auto name = socket_name();
	name.copy(address.sun_path, name.size(), sizeof(address.sun_path));

	if (connect(client_socket, reinterpret_cast<sockaddr*>(&address), sizeof(address)) < 0) {
		throw runtime_error("connection error");
	}
}

tub::service::client::~client()
{
	close(client_socket);
}

void tub::service::client::kill_server()
{
	service_command_message msg = {
		.command = service_command::kill_service
	};
	send_message(msg);
}

void tub::service::client::set_timeout(std::chrono::seconds timeout)
{
	service_command_message msg = {
		.command = service_command::set_timeout,
		.value = static_cast<std::int32_t>(timeout.count())
	};
	send_message(msg);
}

void tub::service::client::set_standby_setpoint(float degrees_celsius)
{
	service_command_message msg = {
		.command = service_command::set_standby_setpoint,
		.value = static_cast<std::int32_t>(degrees_celsius * 1000)
	};
	send_message(msg);
}

void tub::service::client::set_ready_setpoint(float degrees_celsius)
{
	service_command_message msg = {
		.command = service_command::set_ready_setpoint,
		.value = static_cast<std::int32_t>(degrees_celsius * 1000)
	};
	send_message(msg);
}

void tub::service::client::set_circulation_mode(circulation_mode mode)
{
	service_command_message msg = {
		.command = service_command::set_circulation_mode,
		.value = static_cast<std::int32_t>(mode)
	};
	send_message(msg);
}

void tub::service::client::set_heat_mode(heat_mode mode)
{
	service_command_message msg = {
		.command = service_command::set_heat_mode,
		.value = static_cast<std::int32_t>(mode)
	};
	send_message(msg);
}

void tub::service::client::set_jet_mode(bool active)
{
	service_command_message msg = {
		.command = service_command::set_jet_mode,
		.value = active ? 1 : 0
	};
	send_message(msg);
}

tub::service::tub_status_data tub::service::client::read_status()
{
	service_command_message msg = {
		.command = service_command::read_status
	};
	return send_message(msg).status;
}

tub::service::service_response_message tub::service::client::send_message(const service_command_message& msg)
{
	if (write(client_socket, &msg, sizeof(msg)) != sizeof(msg)) {
		throw runtime_error("socket write failed");
	}

	tub::service::service_response_message result;
	if (read(client_socket, &result, sizeof(result)) != sizeof(result)) {
		throw runtime_error("socket read failed");
	}

	if (result.result != tub::service::service_result_code::ok) {
		throw runtime_error("service error");
	}

	return result;
}
