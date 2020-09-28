#pragma once
#include <mutex>
#include "tub/controller/controller.h"

#include "request_handler.h"
#include "connection.h"

namespace tub::service {
	class session {
	public:
		session(service::connection connection);
		~session();

		session(const session&) = delete;
		session& operator=(const session&) = delete;

		session(session&&);
		session& operator=(session&&);

		bool update_state(const controller& controller);
        void receive(request_handler& handler);
        void transmit();

	private:
        struct state_cache {
            controller_config config;
            user_controls controls;
            controller_input_state input;
            controller_timer_state timers;
            controller_output_state outputs;
        };

        std::mutex sync;
        service::connection connection;
        object_type query_mask = no_object;
        object_type data_mask = no_object;
        object_type ready_mask = no_object;
        state_cache cache;
	};
}
