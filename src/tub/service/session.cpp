#include "session.h"

#include <condition_variable>
#include <exception>

using namespace std;
using namespace tub;

namespace {
    template <class T>
    bool update_cache(
            object_type object,
            const T& new_value,
            T& current_value,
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
}

session::session(service::connection connection)
    : connection(move(connection))
{
}

session::~session() = default;

bool session::update_state(const controller& controller)
{
    lock_guard guard(sync);
    return (
        update_cache(config_object, controller.configuration(), cache.config, ready_mask, data_mask) &&
        update_cache(controls_object, controller.controls(), cache.controls, ready_mask, data_mask) &&
        update_cache(input_object, controller.inputs(), cache.inputs, ready_mask, data_mask) &&
        update_cache(output_object, controller.outputs(), cache.outputs, ready_mask, data_mask) &&
        update_cache(timers_object, controller.timers(), cache.timers, ready_mask, data_mask)
    );
}

void session::recieve(request_handler& handler)
{
    auto set_query = [&sync, this](object_type mask) {
        lock_guard guard(sync);
        query_mask = mask;
        data_mask = no_object;
        ready_mask = no_object;
    };

    auto request = connection.recieve_request();
    switch (request.command) {
        case service_command::shutdown:
            set_query(no_object);
            handler.shutdown();
            connection.transmit_response(service_result_code::ok);
            break;

        case service_command::write:
            switch (request.object) {
                case service_object::config:
                    handler.configure(connection.receive_config());
                    set_query(config_object);
                    handler.request_update();
                    break;

                case service_object::controls:
                    handler.control(connection.receive_controls());
                    set_query(controls_object);
                    handler.request_update();
                    break;

                default:
                    connection.transmit(service_result_code::bad_param);
                    break;
            }
            break;

        case service_command::read:
            set_query(request.object);
            handler.request_update();
            break;
    }
}

void session::transmit()
{
    unique_lock guard(sync);
    if (ready_mask) {
        auto transmit_mask = exchange(ready_mask, no_object);

        if (!(query_mask & watch_mode)) {
            query_mask &= ~transmit_mask;
            data_mask &= ~transmit_mask;
        }

        auto data = cache;
        guard.unlock();

        if (transmit_mask & config_object)
            connection.transmit_object(data.config);

        if (transmit_mask & controls_object)
            connection.transmit_object(data.controls);

        if (transmit_mask & input_object)
            connection.transmit_object(data.input);

        if (transmit_mask & output_object)
            connection.transmit_object(data.output);

        if (transmit_mask & timers_object)
            connection.transmit_object(data.timers);
    }
}
