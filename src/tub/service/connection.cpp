#include "session.h"
#include <cstddef>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>

using namespace std;
using namespace std;

namespace {
	template<class T>
	T receive_object(int socket)
	{
		T result;
		auto result = ::recv(socket, &result, sizeof(T), MSG_WAITALL);
		if (result != sizeof(T)) {
			throw connection_error();
		}

		return result;
	}

	template<class T>
	void transmit_raw(int socket, const T& value)
	{
		int result = ::send(socket, &value, sizeof(T), MSG_NOSIGNAL);
		if (result == -1) {
			throw connection_error();
		}
	}

	template <class T>
	void transmit_object(int socket, object_type body_type, const T& body)
	{
		transmit_raw(socket, service_response_message{ service_result_code::ok, body_type });
		transmit_raw(socket, body);
	}
}

connection::connection(int socket)
	: socket(socket)
{
}

connection::~connection()
{
	close(socket);
}

connection::connection(connection&& other)
	: socket(other.socket)
{
	other.socket = 0;
}

connection& connection::operator=(connection&& other)
{
	close();
	socket = other.socket;
	other.socket = 0;
}

void connection::transmit(service_result_code code)
{
	connection::transmit_raw(socket, response_message{ code, service_object::none });
}

void connection::transmit(service_command command, object_type object)
{
	transmit_raw(socket, request_message{ command, object });
}

void connection::transmit(const object_type_list& objects)
{
	transmit_raw(socket, objects);
}

void connection::transmit(const controller_config& body)
{
	transmit_object(socket, service_object::config, body);
}

void connection::transmit(const user_controls& body)
{
	transmit_object(socket, service_object::controls, body);
}

void connection::transmit(const controller_input_state& body)
{
	transmit_object(socket, service_object::input, body);
}

void connection::transmit(const controller_timer_state& body)
{
	transmit_object(socket, service_object::timers, body);
}

void connection::transmit(const controller_output_state& body)
{
	transmit_object(socket, service_object::outputs, body);
}

service_command_message connection::receive_header()
{
	return receive_object<service_command_message>(socket);
}

controller_config connection::receive_config()
{
	return receive_object<controller_config>(socket);
}

user_controls connection::receive_controls()
{
	return receive_object<user_controls>(socket);
}

controller_input_state connection::receive_inputs()
{
	return receive_object<controller_input_state>(socket);
}

controller_output_state connection::receive_outputs()
{
	return receive_object<controller_output_state>(socket);
}

controller_timer_state connection::receive_timers()
{
	return receive_object<controller_timer_state>(socket);
}

object_type_list connection::recieve_object_type_list()
{
	return receive_object<object_type_list>(socket);
}

void connection::close()
{
	if (socket) {
		::close(socket);
		socket = 0;
	}
}
