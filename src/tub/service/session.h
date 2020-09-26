#pragma one
#include <unique_ptr>
#include "tub/controller/controller.h"

#include "request_handler.h"
#include "connection.h"

namespace tub::service {
	class session {
	public:
		session(service::connection connection, request_handler& handler);

		~session();

		session(const session&) = delete;
		session& operator=(const session&) = delete;

		session(session&&);
		session& operator=(session&&);

		bool active() const;
		void update(const controller& controller);

		void close();

	private:
		struct session_worker;
		std::unique_ptr<session_worker> state;
	};
}
