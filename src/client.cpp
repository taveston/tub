#include "tub/service/client.h"

#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>

#include <stdexcept>

#include <errno.h>

using namespace std;
using namespace tub::service;

namespace {
	struct connection {
		connection()
		{
			client_socket = socket(AF_UNIX, SOCK_STREAM, 0);
			if (client_socket < 0) {
				throw runtime_error("error opening socket");
			}

			sockaddr_un address = { 0 };
			address.sun_family = AF_UNIX;
			strcpy(address.sun_path, socket_name());

			if (connect(client_socket, reinterpret_cast<sockaddr*>(&address), sizeof(address)) != 0) {
				throw runtime_error("connection error");
			}
		}

		~connection()
		{
			close(client_socket);
		}

		service_response_message send_message(const service_command_message& msg)
		{
			if (write(client_socket, &msg, sizeof(msg)) != sizeof(msg)) {
				throw runtime_error("socket write failed");
			}

			service_response_message result;
			if (read(client_socket, &result, sizeof(result)) != sizeof(result)) {
				throw runtime_error("socket read failed");
			}

			if (result.result != service_result_code::ok) {
				throw runtime_error("service error");
			}

			return result;
		}

	private:
		int client_socket;
	};
}

client::client() = default;
client::~client() = default;

void client::kill_server()
{
	connection().send_message({
		.command = service_command::kill_service
	});
}

void client::set_timeout(std::chrono::seconds timeout)
{
	connection().send_message({
		.command = service_command::set_timeout,
		.value = static_cast<std::int32_t>(timeout.count())
	});
}

void client::set_standby_setpoint(float degrees_celsius)
{
	connection().send_message({
		.command = service_command::set_standby_setpoint,
		.value = static_cast<std::int32_t>(degrees_celsius * 1000)
	});
}

void client::set_ready_setpoint(float degrees_celsius)
{
	connection().send_message({
		.command = service_command::set_ready_setpoint,
		.value = static_cast<std::int32_t>(degrees_celsius * 1000)
	});
}

void client::set_circulation_mode(circulation_mode mode)
{
	connection().send_message({
		.command = service_command::set_circulation_mode,
		.value = static_cast<std::int32_t>(mode)
	});
}

void client::set_heat_mode(heat_mode mode)
{
	connection().send_message({
		.command = service_command::set_heat_mode,
		.value = static_cast<std::int32_t>(mode)
	});
}

void client::set_jet_mode(bool active)
{
	connection().send_message({
		.command = service_command::set_jet_mode,
		.value = active ? 1 : 0
	});
}

tub_status_data client::read_status()
{
	return connection().send_message({
		.command = service_command::read_status
	}).status;
}
