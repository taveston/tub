#include "session.h"
#include <cstddef>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>

using namespace tub::service;
using namespace tub;
using namespace std;

namespace {
	template<class T>
	T receive_raw(int socket)
	{
		T object;
		ssize_t result = ::recv(socket, &object, sizeof(T), MSG_WAITALL);
		if (result != sizeof(T)) {
			throw connection_error();
		}

		return object;
	}

	template<class T>
	void transmit_raw(int socket, const T& value)
	{
		int result = ::send(socket, &value, sizeof(T), MSG_NOSIGNAL);
		if (result == -1) {
			throw connection_error();
		}
	}
}

connection::connection(int socket)
	: socket(socket)
{
}

connection::~connection()
{
	close();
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
	return *this;
}

void connection::transmit_response(result_code code, object_type object)
{
	transmit_raw(socket, response_message{ code, no_object });
}

void connection::transmit_request(service_command command, object_type object)
{
	transmit_raw(socket, request_message{ command, object });
}

void connection::transmit_object(const controller_config& body)
{
	transmit_response(result_code::ok, config_object);
	transmit_raw(socket, body);
}

void connection::transmit_object(const user_controls& body)
{
	transmit_response(result_code::ok, controls_object);
	transmit_raw(socket, body);
}

void connection::transmit_object(const controller_input_state& body)
{
	transmit_response(result_code::ok, input_object);
	transmit_raw(socket, body);
}

void connection::transmit_object(const controller_timer_state& body)
{
	transmit_response(result_code::ok, timers_object);
	transmit_raw(socket, body);
}

void connection::transmit_object(const controller_output_state& body)
{
	transmit_response(result_code::ok, output_object);
	transmit_raw(socket, body);
}

request_message connection::receive_request()
{
	return receive_raw<request_message>(socket);
}

response_message connection::receive_response()
{
	return receive_raw<response_message>(socket);
}

controller_config connection::receive_config()
{
	return receive_raw<controller_config>(socket);
}

user_controls connection::receive_controls()
{
	return receive_raw<user_controls>(socket);
}

controller_input_state connection::receive_inputs()
{
	return receive_raw<controller_input_state>(socket);
}

controller_output_state connection::receive_outputs()
{
	return receive_raw<controller_output_state>(socket);
}

controller_timer_state connection::receive_timers()
{
	return receive_raw<controller_timer_state>(socket);
}

void connection::close()
{
	if (socket) {
		::close(socket);
		socket = 0;
	}
}
