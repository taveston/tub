#pragma once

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
        status,
        controls
    };

	struct service_command_message {
        service_command command;
		service_object object;
        union {
            tub_config config;
            tub_controls controls;
	    int value;
        } data = {};
    };

	struct service_response_message {
		service_result_code result;
        union {
            tub_status status;
            tub_config config;
            tub_controls controls;
        } data = { };

        service_response_message(service_result_code result = service_result_code::ok)
            : result(result) { }

        service_response_message(tub_status status)
            : result(service_result_code::ok), data{ .status = status } { }

        service_response_message(tub_config config)
            : result(service_result_code::ok), data{.config = config} { }

        service_response_message(tub_controls controls)
            : result(service_result_code::ok), data{.controls = controls} { }
    };
}
