#include <chrono>
#include <iomanip>
#include <iostream>
#include <thread>
#include <string>
#include <string_view>
#include <charconv>

#include "tub/hardware/unipi.h"

using namespace tub::hardware;
using namespace std;

[[noreturn]]
void invalid_input(string_view reason)
{
	string msg = "invalid command line ("s;
	msg += reason;
	msg += ")";

	throw runtime_error(msg);
}

int parse_index(string_view state)
{
	if (state == "all") {
		return unipi_all;
	}


	int result = 0;
	auto [ptr, ec] = from_chars(state.begin(), state.end(), result);
	if (ec != errc()) {
		invalid_input("invalid integer");
	}

	if (result < 0 || result > 7) {
		invalid_input("relay number out of range");
	}

	return result - 1;
}

bool parse_bool(string_view state)
{
	if (state == "on") {
		return true;
	} else if (state == "off") {
		return false;
	} else {
		invalid_input("invalid relay state");
	}
}

int set_output(int index, bool state)
{

	auto unipi = tub::hardware::unipi();
	unipi.activate_relay(index, state);
	unipi.sync();
	return 0;
}

int watch_inputs()
{
	auto unipi = tub::hardware::unipi();
	unipi.configure_digital_input(unipi_all, true);
	unipi.configure_analogue_input(unipi_all, true, mcp3422_precision::precision_18bit, mcp3422_gain::x4);

	while (true) {
		unipi.sync();
		cout << '\r';

		for (int i = 0; i < unipi.analogue_input_count(); ++i) {
			cout << "AI" << (i + 1) << " = " << unipi.analogue_input(i) << " ";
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

	return 0;
}

int main(int argc, char* argv[])
{
	try {
		if (argc < 2) {
			invalid_input("too few arguments");
		}

		if ("relay"s == argv[1]) {
			if (argc < 4) {
				invalid_input("wrong argument count");
			}

			return set_output(parse_index(argv[2]), parse_bool(argv[3]));
		}

		if ("watch"s == argv[1]) {
			return watch_inputs();
		}

		invalid_input("unknown command");

	} catch (exception& e) {
		cout << e.what() << endl;;
		return 1;
	} catch (...) {
		cout << "unknown exception thrown" << endl;;
		return 1;
	}
}
