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

void client::shutdown_server()
{
	connection().send_message({
        .command = service_command::shutdown
	});
}

tub_config client::configuration()
{
	connection().send_message({
        .command = service_command::read,
        .field = service_field::config
	}).data.config;
}

tub_status client::status()
{
	connection().send_message({
        .command = service_command::read,
        .field = service_field::status
	}).data.status;
}

tub_control client::controls()
{
	connection().send_message({
        .command = service_command::read,
        .field = service_field:controls:
	}).data.controls;
}

void client::configure(tub_config config)
{
    // TODO
	connection().send_message({
        .command = service_command::write,
        .field = service_field:config:
	}).data.controls;
}

void client::control(tub_controls controls)
{
    // TODO
	connection().send_message({
        .command = service_command::write,
        .field = service_field:controls:
	}).data.controls;
}
