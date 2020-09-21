#pragma once
#include "tub/user_controls.h"
#include "tub/controller_config.h"
#include "tub/controller_state.h"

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
        shutdown,
        read,
        write
    };

	enum class service_object : int {
        config,
        controls,
		input,
		output,
		timers
    };

	struct service_command_message {
        service_command command;
		service_object object;
        union {
            controller_config config;
            user_controls controls;
        } data = {};
    };

	struct service_response_message {
		service_result_code result;
        union {
            controller_config config;
            user_controls controls;
			controller_input_state input;
			controller_timer_state timers;
			controller_output_state output;
        } data = { };

        service_response_message(service_result_code result = service_result_code::ok)
            : result(result) { }

        service_response_message(controller_config config)
            : result(service_result_code::ok), data{.config = config} { }

        service_response_message(user_controls controls)
            : result(service_result_code::ok), data{.controls = controls} { }

        service_response_message(controller_input_state state)
            : result(service_result_code::ok), data{ .input = state } { }

        service_response_message(controller_output_state state)
            : result(service_result_code::ok), data{ .output = state } { }

        service_response_message(controller_timer_state state)
            : result(service_result_code::ok), data{ .timers = state } { }
    };
}
