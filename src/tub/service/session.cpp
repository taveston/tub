#include "session.h"

#include <condition_variable>
#include <exception>
#include <mutex>
#include <thread>
#include <utility>
#include <variant>
#include <syslog.h>

using namespace std;
using namespace tub;

namespace {
	using buffer_type = variant<
		monostate,
		controller_config,
		user_controls,
		controller_input_state,
		controller_timer_state,
		controller_output_state
	>;

	enum worker_status { waiting, receive, send, shutdown, closed };

	struct object_buffer {
		controller_config config;
		user_controls controls;
		controller_input_state input;
		controller_timer_state timers;
		controller_output_state outputs;
	};

	constexpr bool is_valid_object(object_type type)
	{
		return (message.object == object_type::config ||
				message.object == object_type::controls ||
				message.object == object_type::input ||
				message.object == object_type::output ||
				message.object == object_type::timers);
	}
}

struct session::session_worker {
	mutex sync;
	condition_variable wake;
	thread worker;
	exception_ptr fault;
	object_type_list requested_objects = {};
	object_type_list updated_objects = {};
	worker_status status = worker_status::receive;
	bool subscribed = false;
	handler* handler = nullptr;
	object_buffer buffer;

	bool process_request(service::connection& connection, object_type_list& requests, bool& subscribe)
	{
		auto header = connection.receive_header();
		requests = {};
		subscribe = false;

		switch (header.command) {
			case service_command::shutdown:
				session.send_result(service_result_code::ok);
				handler->shutdown();
				return true;

			case service_command::write:
				switch (message.object) {
					case service_object::config:
						handler->configure(connection.receive_config());
						requests = { object_type::config };
						return false;

					case service_object::controls:
						handler->control(connection.receive_controls());
						requests = { object_type::controls };
						return false;

					default:
						connection.transmit(service_result_code::bad_param);
						return true;
				}

			case service_command::watch:
			   if (message.object == object_type::many) {
					subscribe = true;
					requests = connection.recieve_object_type_list();

					for (auto obj : requests) {
						if (obj != object_type::none && !obj.is_valid_object(obj)) {
							connection.transmit(service_result_code::bad_param);
							return true;
						}
					}

					return false;
			   }
			   [[fallthrough]]

			case service_command::read:
				if (!is_valid_object(message.object)) {
					session.write_response(service_result_code::bad_param);
					return true;
				} else {
					requests = { message.object };
					return false;
				}

			default:
				session.write_response(service_result_code::bad_param);
				return true;
		}
	}

	void transmit_objects(connection& connection, const object_type_list& objects, const object_buffer& data)
	{
		for (auto object : objects) {
			switch (object) {
				case service_object::config:
					connection.transmit(data.config);
					continue;

				case service_object::controls:
					connection.transmit(data.controls;
					continue;

				case service_object::input:
					connection.transmit(data.input);
					continue;

				case service_object::output:
					connection.transmit(data.output);
					continue;

				case service_object::timers:
					connection.transmit(data.timers);
					continue;

				case object_type::none:
					return;
			}
		}
	}

	void service_connection(service::connection& connection)
	{
		unique_lock guard { sync };
		try {
			while (state != shutdown) {
				if (state == receive) {
					guard.unlock();

					object_type_list requests = {};
					bool should_subscribe = false;
					bool finished = process_request(connection, requests, subscribe);
					guard.lock();

					state = finished ? shutdown : waiting;
					if (state == waiting) {
						requested_objects = requests;
						subscribed = should_subscribe;

						guard.unlock();
						handler->request_update(*this);
						guard.lock();
					}
				}

				if (state == send) {
					auto local = buffer;
					auto updated = updated_objects;
					guard.unlock();

					for (auto update : updated) {
					}

					guard.lock();

					state = subscribed ? waiting : shutdown;
				}

				if (state != shutdown) {
					wake.wait(guard);
				}
			}
		}
		catch (connection_error&) {
			syslog("connection closed by client");
			if (!guard.owns_lock()) {
				guard.lock();
			}
		}
		catch (...) {
			if (!guard.owns_lock()) {
				guard.lock();
			}
			fault = current_exception();
		}

		state = closed;
	}
};

session::session(service::connection connection, request_handler& handler) :
	state(make_unique<session_state>())
{
	state->handler = &handler;

	condition_variable started;

	state->worker = thread([&state, &connection]() {
		started.notify_one();
		state->service_connection(move(connection)) ;
	});

	unique_lock guard { state->sync };
	started.wait(guard);
}

session::~session()
{
	close();
}

session::session(session&& other) = default;
session& session::operator=(session&& other) = default;

bool session::active() const
{
	if (!state) {
		return false;
	}

	lock_guard guard { state->sync };
	return state->status != closed;
}

void session::close()
{
	if (state) {
		unique_lock guard { state->sync };
		state->status = shutdown;
		guard.unlock();
		state->worker.join();

		auto fault = state->fault;
		state = nullptr;

		if (fault) {
			rethrow_exception(s);
		}
	}
}

void session::update(const controller& controller)
{
	auto check_update = [this](const auto& new_value, auto& old_value) {
		if (old_value != new_value) {
			old_value = new_value;
			return true;
		} else {
			return false;
		}
	};

	auto update_object = [this](const controller& controller, object_type object) -> buffer_type
	{
		switch (requested_object)
		{
			case service_object::config:
				return check_update(controller.config(), state->buffer.config);

			case service_object::controls:
				return check_update(controller.controls(), state->buffer.controls);

			case service_object::input:
				return check_update(controller.inputs(), state->buffer.input);

			case service_object::output:
				return check_update(controller.outputs(), state->buffer.output);

			case service_object::timers:
				return check_update(controller.timers(), state->buffer.timers);

			default:
				return false;
		}
	};

	if (state) {
		unique_lock guard { state->sync };

		// if the worker has thrown an exception, rethrow it now
		if (state->fault) {
			guard.unlock();
			close();
		}

		auto last_updated = begin(state->updated_objects);

		for (auto object_type : state->requested_objects) {
			if (update_object(controller, object_type)) {
				state->updated_objects[last_updated++] = object_type;
			}
		}

		*last_updated = object_type::none;

		if (last_updated != begin(state->updated_objects)) {
			state = send;
			wake.notify_one();
		}
	}
}
