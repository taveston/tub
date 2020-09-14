#include "tub/hardware/unipi_device.h"
#include "tub/logic_controller.h"

#include <chrono>
#include <future>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <thread>

using namespace std;
using namespace tub;

mutex sync;
unipi_device unipi;
relay_controller relays(unipi);
tub_sensors sensors(unipi);
logic_controller logic(relays, sensors, unipi);
bool quit = false;

void print_status()
{
	cout << setfill(' ') << setw(80) << '\r';

	cout << "TEMP " << setw(4) << fixed << setprecision(1)
		 << sensors.temperature() << " / " << logic.current_setpoint() << ' ';

	if (logic.heat_required()) {
		cout << "(HR) ";
	}

	if (relays.circulation_active()) {
		if (relays.high_speed_active()) {
			cout << "FAST ";
		} else {
			cout << "SLOW ";
		}
	}

	if (sensors.flow_detected()) {
		cout << "FLOW ";
	}

	if (relays.heater_active()) {
		cout << "HEAT ";
	}

	if (relays.high_speed_active()) {
		cout << "JETS ";
	}

	if (relays.lights_active()) {
		cout << "LIGHTS ";
	}
}

void update_loop()
{
	using clock = chrono::high_resolution_clock;

	auto next_iteration = clock::now();
	auto lock = unique_lock(sync);

	logic.on_status_change([](const char* status) {
		cout << '\n' << status << '\n';
	});

	while (!quit) {
		lock.unlock();

		this_thread::sleep_until(next_iteration);
		next_iteration = clock::now() + 10ms;

		lock.lock();
		logic.update();
		sensors.update();
		unipi.sync();

		print_status();
	};
}

int main()
{
	try {
		auto worker  = async(launch::async, &update_loop);
		while (worker.wait_for(1s) != future_status::ready) {
			char key = cin.get();
			auto lock = lock_guard(sync);
			switch (key) {
				case 'q':
					quit = true;
					break;
			}
		}

		worker.get();
	} catch (exception& e) {
		cout << "terminating due to unhandled exception (" << typeid(e).name() << "):\n";
		cout << e.what() << '\n';
		unipi.activate_relay(unipi_all, false);
		return 1;
	} catch (...) {
		cout << "terminating due to unhandled exception (unknown)\n";
		unipi.activate_relay(unipi_all, false);
		return 1;
	}

	unipi.activate_relay(unipi_all, false);
	return 0;
}

