#include "tub/hardware/unipi_device.h"
#include "tub/logic_controller.h"

#include <chrono>
#include <future>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <thread>
#include <string>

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
	cout << '\r' << '[';

	if (!sensors.ready()) {
		cout << "----";
	} else {
		cout << setw(4) << fixed << setprecision(1) << sensors.temperature();
	}

	cout << '/' << setw(4) << fixed << setprecision(1) << logic.current_setpoint();
	cout << ' ';

	if (sensors.flow_detected()) {
		cout << "flow ";
	} else {
		cout << "     ";
	}

	if (relays.circulation_active()) {
		if (relays.high_speed_active()) {
			cout << "fast ";
		} else {
			cout << "slow ";
		}
	} else {
		cout << "     ";
	}

	if (relays.heater_active()) {
		cout << "heat ";
	} else {
		cout << "     ";
	}

	if (relays.high_speed_active()) {
		cout << "jets ";
	} else {
		cout << "     ";
	}

	if (relays.lights_active()) {
		cout << "lights ";
	} else {
		cout << "       ";
	}


	cout << "]>" << flush;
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
		print_status();
		lock.unlock();

		this_thread::sleep_until(next_iteration);
		next_iteration = clock::now() + 10ms;

		lock.lock();
		logic.update();
		sensors.update();
		unipi.sync();
	};
}

void process_command(string_view command)
{
	auto lock = lock_guard(sync);

	if (command == "q") {
		quit = true;
	} else if (command == "r") {
		logic.change_heat_mode(heat_mode::ready);
		cout << "Enter ready mode\n";
	} else if (command == "s") {
		logic.change_heat_mode(heat_mode::standby);
		cout << "Enter standby mode\n";
	} else if (command == "h") {
		logic.change_circulation_mode(circulation_mode::fast);
		cout << "Circulation = high\n";
	} else if (command == "l") {
		logic.change_circulation_mode(circulation_mode::slow);
		cout << "Circulation = slow \n";
	}
}

int main()
{
	try {
		auto worker  = async(launch::async, &update_loop);
		auto command = string();;
		while (worker.wait_for(1s) != future_status::ready) {
			cin >> command;
			process_command(command);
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

