#pragma once
#include "tub/utils/flags_enum.h"

namespace tub::service
{
	constexpr const char* socket_name() {
		return "/run/tub.socket";
	}

	constexpr int maximum_watches() { return 8; }

    enum class service_result_code : short {
        bad_param = -2,
        error = -1,
        ok = 0,
    };

	enum class service_command : short {
		// Causes the server to exit
        shutdown,

		// The server responds with the object specified in the `object` field.
        read,

		// The server replaces the object specified in the object field. The client must follow the
		// command header with the new binary representation of the object.
        write,

		// The server replies with the object(s) specified in the `object` field and continues to do
		// so when it is modified until the client closes the connection.
		watch
    };


	enum class object_type : short {
        none = 0x0000,
        config = 0x0001,
        controls = 0x0002,
		input = 0x0004,
		output = 0x0008,
		timers = 0x0010,
    };

	struct request_header {
		service_command command;
		object_type object;
	};

	struct response_header {
		service_result_code result;
		object_type object;
	};
}
