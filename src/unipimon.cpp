#include <chrono>
#include <iomanip>
#include <iostream>
#include <thread>

#include "tub/hardware/unipi.h"

using namespace tub;
using namespace std;

int main()
{
	auto unipi = tub::unipi();
	unipi.configure_digital_input(unipi_all, true);
	unipi.configure_analog_input(unipi_all, true, mcp3422_precision::precision_18bit, mcp3422_gain::x4);

	while (true) {
		unipi.sync();
		cout << '\r';

		for (int i = 0; i < unipi.analog_input_count(); ++i) {
			cout << "AI" << (i + 1) << " = " << unipi.analog_input(i) << " ";
		}

		for (int i = 0; i < unipi.digital_input_count(); ++i) {
			if (unipi.digital_input(i)) {
				cout << "I" << setw(2) << setfill('0') << (i + 1) << ' ';
			} else {
				cout << "    ";
			}
		}

		this_thread::sleep_for(10ms);
	}

	cout << "\n";

	return 0;
}
