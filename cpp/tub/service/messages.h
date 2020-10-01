#pragma once
#include "tub/controller/controller_state.h"
#include "tub/controller/controller_config.h"
#include "tub/controller/user_controls.h"

namespace tub::service
{
	constexpr const char* socket_name() {
		return "/run/tub.socket";
	}

    enum class result_code : short {
        bad_param = -2,
        error = -1,
        ok = 0,
    };

	enum class service_command : short {
        none = 0,

        // Causes the service to terminate gracefully. The object_type is ignored.
        shutdown,

        // The request message must contain a single object_type. The if the response messsage
        // result is "ok" the messsage will be followed by the binary representation of the
        // requested object.
        //
        // The request message contains a bitwise combination of object_types. The server will
        // transmit a response message for each object in the request in an unspecified order. If
        // the watch_mode flag is set in the object mask, the service will continue to send messages
        // every time the state of an object changes until another command is recieved. The
        // object_type can be set to no_object which can be used to terminate an active watch.
        read,

        // The request message must contain a single object_type. If the the response messsage
        // result is "ok" the messsage will be followed by the new binary representation of the
        // updated object.
        write
    };

	using object_type = short;

    inline constexpr object_type no_object = 0x0000;
    inline constexpr object_type config_object = 0x0001;
    inline constexpr object_type controls_object = 0x0002;
    inline constexpr object_type input_object = 0x0004;
    inline constexpr object_type output_object = 0x0008;
    inline constexpr object_type timers_object = 0x0010;
    inline constexpr object_type watch_mode = 0x8000;

    struct request_message {
        service_command command;
        service::object_type object_type;
    };

    struct response_message {
        result_code result;
        service::object_type object_type;
    };

    template <class T>
    constexpr object_type get_object_type()
    {
        if constexpr (std::is_same_v<T, controller_config>)
            return config_object;

        if constexpr (std::is_same_v<T, user_controls>)
            return controls_object;

        if constexpr (std::is_same_v<T, controller_input_state>)
            return input_object;

        if constexpr (std::is_same_v<T, controller_output_state>)
            return output_object;

        if constexpr (std::is_same_v<T, controller_timer_state>)
            return timers_object;

        return no_object;
    }

    template <class T>
    constexpr object_type get_object_type(const T&)
    {
	    return get_object_type<T>();
    }

    template <class ...T>
    constexpr object_type get_object_types()
    {
        return (get_object_type<T>() | ...);
    }
}
