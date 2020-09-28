#include "tub/service/server.h"

#include <chrono>
#include <thread>
#include <syslog.h>

using namespace tub;
using namespace tub::service;
using namespace std;

namespace {
    const char* format_notification(notification_type type)
    {
        switch (type) {
            case notification_type::fault:
                return "controller: fault";

            case notification_type::heat_requested:
                return "controller: heat requested";

            case notification_type::heat_supplied:
                return "controller: heat supplied";

            case notification_type::ready:
                return "controller: ready";

            case notification_type::timeout:
                return "controller: timeout";

            case notification_type::pump_activation:
                return "controller: pump activiated";

            case notification_type::jet_activation:
                return "controller: jets activiated";

            default:
                return nullptr;
        }
    }
}

server::server()
	: storage(unipi), relays(unipi), sensors(unipi), logic(relays, sensors, storage)
{
    logic.subscribe([](notification_type type) {
        const char* msg = format_notification(type);
        if (msg) {
            syslog(LOG_NOTICE, "%s", msg);
        } else {
            syslog(LOG_NOTICE, "controller: notification type %i", static_cast<int>(type));
        }
    });
}

server::~server()
{
	// always try to shut everything down on exit
    relays.activate_heater(false);
    relays.activate_circulation_pump(false);
    relays.activate_high_speed(false);
    relays.activate_jets(false);
    relays.activate_lights(false);
}

void server::configure(const controller_config& config) override
{
    lock_guard guard(sync);
	logic.control(controls);
}

void server::control(const user_controls& controls) override
{
    lock_guard guard(sync);
	logic.control(controls);
}

void server::control(const user_controls& controls) override
{
    lock_guard guard(sync);
	logic.control(controls);
}

void server::shutdown() override
{
    quit.set(true, memory_order_relaxed);
    wake.notify_one();
}

void server::request_update() override
{
    update_pending.set(true, memory_order_relaxed);
    wake.notify_one();
}

void server::run()
{
	using clock = chrono::high_resolution_clock;
	auto next_iteration = clock::now() + 200ms;
	unique_lock guard(sync);

    bool abort = false;
	while (!abort) {
		// Logic update
		unipi.sync_inputs();
		logic.update();
		unipi.sync_outputs();

        // Make new state available to any connected clients
        do {
            abort = quit.load(memory_order_relaxed);
            if (update_pending.load(memory_order_relaxed)) {
                update_pending.set(false, memory_order_relaxed);
                connection_manager.update_state(logic);
            }
        }
        while (!abort && wake.wait_until(guard, next_iteration) == cv_status::no_timeout);

		next_iteration = clock::now() + 200ms;
	}
}
