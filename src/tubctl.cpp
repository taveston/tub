#include "tub/hardware/unipi_device.h"
#include "tub/logic_controller.h"

#include <iostream>
#include <chrono>
#include <thread>

using namespace std;
using namespace tub;

int main()
{
	unipi_device unipi;
	relay_controller relays(unipi);
	tub_sensors sensors(unipi);
	logic_controller logic(relays, sensors, unipi);

	try {
		while (true) {
			auto next_iteration = chrono::high_resolution_clock::now() + 10ms;

			logic.update();
			sensors.update();
			unipi.sync();

			this_thread::sleep_until(next_iteration);
		}
	} catch (...) {
		unipi.activate_relay(unipi_all, false);
		return 1;
	}

	unipi.activate_relay(unipi_all, false);
	return 0;
}

