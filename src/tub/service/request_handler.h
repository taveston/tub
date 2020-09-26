#pragma once

namespace tub::service {
	struct request_handler {
		virtual void shutdown() = 0;
		virtual void configure(const controller_config& config) = 0;
		virtual void control(const user_controls& controls) = 0;
		virtual void request_update(session& session) = 0;
		virtual ~request_handler() = default;
	};
}
