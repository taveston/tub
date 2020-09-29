#include "client.h"
#include "tub/service/messages.h"

#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <stdexcept>
#include <cstring>

using namespace std;
using namespace tub;
using namespace tub::service;

namespace {
    template <class T>
    T recieve_object(service::client& client)
    {
        auto result = client.recieve();
        if (auto* value = get_if<T>(&result)) {
            return *value;
        } else {
            throw runtime_error("unexpected response");
        }
    }

    template <class T>
    T query_single(service::client& client)
    {
        constexpr auto type = get_object_types<T>();
        static_assert(type != no_object);

        client.send_query(type);
        auto result = client.recieve();
        if (auto* value = get_if<T>(&result)) {
            return *value;
        } else {
            throw runtime_error("unexpected response");
        }
    }
}

client::client()
{
	int client_socket = socket(AF_UNIX, SOCK_STREAM, 0);
	if (client_socket < 0) {
		throw runtime_error("error opening socket");
	}

	sockaddr_un address = { 0 };
	address.sun_family = AF_UNIX;
	strncpy(address.sun_path, socket_name(), sizeof(address.sun_family));

	if (connect(client_socket, reinterpret_cast<sockaddr*>(&address), sizeof(address)) != 0)
		throw runtime_error("connection error");

	connection = service::connection(client_socket);
}

client::~client()
{
	connection.close();
}

void client::shutdown_server()
{
	connection.transmit_request(service_command::shutdown);
    auto response = connection.receive_response();
    if (response.result != result_code::ok)
        throw runtime_error("request failed");

    connection.close();
}

controller_config client::configure(controller_config config)
{
	connection.transmit_request(service_command::write, config_object);
    return recieve_object<controller_config>(*this);
}

user_controls client::control(user_controls controls)
{
	connection.transmit_request(service_command::write, controls_object);
    return recieve_object<user_controls>(*this);
}

void client::send_query(object_type objects)
{
    connection.transmit_request(service_command::read, objects);
}

client::any_object client::recieve()
{
	auto response = connection.receive_response();
	if (response.result != result_code::ok) {
		throw runtime_error("request failed");
	}

	switch (response.object_type) {
		case config_object:
			return connection.receive_config();

		case controls_object:
			return connection.receive_controls();

		case input_object:
			return connection.receive_inputs();

		case output_object:
			return connection.receive_outputs();

		case timers_object:
			return connection.receive_timers();

		default:
			throw runtime_error("unexpected response");
	}
}

controller_config client::configuration()
{
    return query_single<controller_config>(*this);
}

controller_input_state client::inputs()
{
    return query_single<controller_input_state>(*this);
}

controller_output_state client::outputs()
{
    return query_single<controller_output_state>(*this);
}

controller_timer_state client::timers()
{
    return query_single<controller_timer_state>(*this);
}

user_controls client::controls()
{
    return query_single<user_controls>(*this);
}
