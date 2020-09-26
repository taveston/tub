#include "client.h"
#include "tub/service/message.h"

#include <unistd.h>
#include <sys/socket.h>
#include <stdexcept>

using namespace std;
using namespace tub::service;

namespace {
	void check_response(object_type expected)
	{
		auto response = conn.receive_response();
		if (response.result != service_result_code::ok)
			throw runtime_error("request failed");
		}

		if (response.object != expected) {
			throw runtime_error("unexpected response");
		}
	}

	void execute_fetch(connection& conn, object_type& object)
	{
		conn.transmit(service_command::read, object);
		check_response(object);
	}
}

client::client()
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

	connection = connection(client_socket);
}

client::~client()
{
	connection.close();
}

void client::shutdown_server()
{
	connection.transmit(service_command::shutdown);
	check_response(object_type::none);
	connection.close();
}

any_object client::start_watch(const object_type_list& objects)
{
	connection.transmit(service_command::watch, object_type::multiple);
	connection.transmit(objects);
	return continue_watch();
}

any_object client::continue_watch()
{
	auto response = connection.receive_response();
	if (response.result != service_result_code::ok) {
		throw runtime_error("request failed");
	}

	switch (response.object) {
		case object_type::config:
			return connection.receive_config();

		case object_type::controls:
			return connection.receive_controls();

		case object_type::input:
			return connection.receive_inputs();

		case object_type::output:
			return connection.receive_outputs();

		case object_type::timers:
			return connection.receive_timers();

		default:
			throw runtime_error("unexpected response");
	}
}

controller_config client::configuration()
{
	execute_fetch(connection, object_type::config);
	return connection.receive_config();
}

controller_input_state client::inputs()
{
	execute_fetch(connection, object_type::input);
	return connection.receive_config();
}

controller_output_state client::outputs()
{
	execute_fetch(connection, object_type::output);
	return connection.receive_outputs();
}

controller_timer_state client::timers()
{
	execute_fetch(connection, object_type::timers);
	return connection.receive_timers();
}

user_controls client::controls()
{
	execute_fetch(connection, object_type::controls);
	return connection.receive_controls();
}

controller_config client::configure(controller_config config)
{
	connection.transmit(service_command::write, object_type::config);
	check_response(object_type::config);
	return connection.receive_config();
}

user_controls client::control(user_controls controls)
{
	connection.transmit(service_command::write, object_type::controls);
	check_response(object_type::controls);
	return connection.receive_controls();
}
