#pragma once
#include "tub/controller/user_controls.h"
#include "tub/controller/controller_config.h"
#include "tub/controller/controller_state.h"

namespace tub::service
{
	constexpr const char* socket_name() {
		return "/run/tub.socket";
	}

    enum class service_result_code : int {
        bad_param = -2,
        error = -1,
        ok = 0,
    };

	enum class service_command : int {
        shutdown = 1,
        read,
        write,
		watch
    };

	enum class service_object : int {
        none = 0,
        config,
        controls,
		input,
		output,
		timers
    };

	struct service_command_message {
        service_command command;
		service_object object;
		/*
        union {
            controller_config config;
            user_controls controls;
        } data = {};
		*/
    };

	struct service_response_message {
		service_result_code result;
		service_object object;

		/*
        union {
            controller_config config;
            user_controls controls;
			controller_input_state input;
			controller_timer_state timers;
			controller_output_state output;
        } data = { };

        service_response_message(service_result_code result = service_result_code::ok)
            : result(result), object(service_object::none) { }

        service_response_message(controller_config config)
            : result(service_result_code::ok), object(service_object::config), data{.config = config} { }

        service_response_message(user_controls controls)
            : result(service_result_code::ok), object(service_object::controls), data{.controls = controls} { }

        service_response_message(controller_input_state state)
            : result(service_result_code::ok), object(service_object::input), data{ .input = state } { }

        service_response_message(controller_output_state state)
            : result(service_result_code::ok), object(service_object::output), data{ .output = state } { }

        service_response_message(controller_timer_state state)
            : result(service_result_code::ok), object(service_object::timers), data{ .timers = state } { }
		*/
    };
}
