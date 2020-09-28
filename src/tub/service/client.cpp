#include "client.h"
#include "tub/service/message.h"

#include <unistd.h>
#include <sys/socket.h>
#include <stdexcept>

using namespace std;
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
        constexpr auto type = get_object_type<T>();
        static_assert(type != object_type::none);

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
    auto response = conn.receive_response();
    if (response.result != service_result_code::ok)
        throw runtime_error("request failed");
    }

	connection.close();
}

controller_config client::configure(controller_config config)
{
	connection.transmit(service_command::write, object_type::config);
    return recieve_object<controller_config>();
}

user_controls client::control(user_controls controls)
{
	connection.transmit(service_command::write, object_type::controls);
    return recieve_object<user_controls>();
}

void client::send_query(object_type obejcts)
{
    connection.transmit(service_command::read, objects);
}

any_object client::recieve()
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
