#include "tub/hardware/unipi.h"
#include "tub/logic_controller.h"

#include <chrono>
#include <thread>

using namespace std;
using namespace tub;

void main()
{
	unipi upi;
	relay_controller relays(unipi);
	tub_sensors sensors(unipi);
	logic_controller logic(relays, sensors);

	while (true) {
		auto next_iteration = high_precision_clock::now() + 10ms;
		logic.update();
		this_thread::sleep_until(next_iteration);
	}
}

