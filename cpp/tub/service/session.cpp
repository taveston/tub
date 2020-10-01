#include "session.h"

#include <condition_variable>
#include <exception>
#include <syslog.h>

using namespace std;
using namespace tub;
using namespace tub::service;

namespace {
    template <class T>
    bool update_cache(
            object_type object,
            const T& new_value,
            T& current_value,
            object_type& query_mask,
            object_type& ready_mask,
            object_type& data_mask)
    {
        if ((query_mask & object) && !((data_mask & object) && current_value == new_value)) {
            current_value = new_value;
            ready_mask |= object;
            data_mask |= object;
            return true;
        } else {
            return false;
        }
    }

    template <class T>
    void transmit_object(service::connection& conn, const T& obj) {
	conn.transmit_response(result_code::ok, get_object_type(obj));
	conn.transmit_object(obj);
    }
}

session::session(service::connection connection)
    : connection(move(connection))
{
}

session::~session() = default;

session::session(session&& other)
{
	*this = move(other);
}

session& session::operator=(session&& other)
{
	connection = move(other.connection);
	query_mask = other.query_mask;
	data_mask = other.data_mask;
	ready_mask = other.ready_mask;
	cache = other.cache;
	return *this;
}

bool session::update_state(const controller& controller)
{
    lock_guard guard(sync);
    return (
        update_cache(config_object, controller.configuration(), cache.config, query_mask, ready_mask, data_mask) ||
        update_cache(controls_object, controller.controls(), cache.controls, query_mask, ready_mask, data_mask) ||
        update_cache(input_object, controller.inputs(), cache.input, query_mask, ready_mask, data_mask) ||
        update_cache(output_object, controller.outputs(), cache.outputs, query_mask, ready_mask, data_mask) ||
        update_cache(timers_object, controller.timers(), cache.timers, query_mask, ready_mask, data_mask)
    );
}

void session::receive(request_handler& handler)
{
    auto set_query = [this](object_type mask) {
        lock_guard guard(sync);
        query_mask = mask;
        data_mask = no_object;
        ready_mask = no_object;
    };

    auto request = connection.receive_request();
    switch (request.command) {
        case service_command::shutdown:
            set_query(no_object);
            handler.shutdown();
            connection.transmit_response(result_code::ok);
            break;

        case service_command::write:
	    syslog(LOG_DEBUG, "session: write command recieved (%#08x)", request.object_type);
            switch (request.object_type) {
                case config_object:
                    handler.configure(connection.receive_config());
                    set_query(config_object);
                    handler.request_update();
                    break;

                case controls_object:
                    handler.control(connection.receive_controls());
                    set_query(controls_object);
                    handler.request_update();
                    break;

                default:
                    connection.transmit_response(result_code::bad_param);
                    break;
            }
            break;

        case service_command::read:
	    syslog(LOG_DEBUG, "session: query recieved (%#08x)", request.object_type);
            set_query(request.object_type);
            handler.request_update();
            break;

		default:
            connection.transmit_response(result_code::bad_param);
			break;
    }
}

void session::transmit()
{
    unique_lock guard(sync);
    if (ready_mask) {
        syslog(LOG_DEBUG, "session: transmiting objects (%#08x)", ready_mask);

        auto transmit_mask = exchange(ready_mask, no_object);

        if (!(query_mask & watch_mode)) {
            query_mask &= ~transmit_mask;
            data_mask &= ~transmit_mask;
        }

        auto data = cache;
        guard.unlock();

        if (transmit_mask & config_object)
            transmit_object(connection, data.config);

        if (transmit_mask & controls_object)
            transmit_object(connection, data.controls);

        if (transmit_mask & input_object)
            transmit_object(connection, data.input);

        if (transmit_mask & output_object)
            transmit_object(connection, data.outputs);

        if (transmit_mask & timers_object)
            transmit_object(connection, data.timers);
    }
}
