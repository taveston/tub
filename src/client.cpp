#include "tub/service/client.h"
#include "tub/service/message.h"

#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>

#include <stdexcept>

#include <errno.h>

using namespace std;
using namespace tub;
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
			int bytes_read = read(client_socket, &result, sizeof(result));
			if (bytes_read != sizeof(result)) {
				printf("%i != %i\n", bytes_read, sizeof(result));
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
	return connection().send_message({
        .command = service_command::read,
        .object = service_object::config
	}).data.config;
}

tub_status client::status()
{
	return connection().send_message({
        .command = service_command::read,
        .object = service_object::status
	}).data.status;
}

controler_input_state client::inputs()
{
	return connection().send_message({
        .command = service_command::read,
        .object = service_object::input
	}).data.input;
}

controler_output_state client::outputs()
{
	return connection().send_message({
        .command = service_command::read,
        .object = service_object::output
	}).data.output;
}

controler_timer_state client::timers()
{
	return connection().send_message({
        .command = service_command::read,
        .object = service_object::timers
	}).data.timers;
}

tub_controls client::controls()
{
	return connection().send_message({
        .command = service_command::read,
        .object = service_object::controls
	}).data.controls;
}

tub_config client::configure(tub_config config)
{
	service_command_message msg = {
		.command = service_command::write,
		.object = service_object::config
	};
	msg.data.config = config;

	return connection().send_message(msg).data.config;
}

tub_controls client::control(tub_controls controls)
{
	service_command_message msg = {
		.command = service_command::write,
		.object = service_object::controls
	};
	msg.data.controls = controls;

	return connection().send_message(msg).data.controls;
}
