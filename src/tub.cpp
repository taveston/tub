#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <thread>

#include "tub/service/client.h"

using namespace std;
using namespace tub::service::status_flags;

tub::circulation_mode parse_circulation_mode(string_view text)
{
	if (text == "off") {
		return tub::circulation_mode::off;
	} else if (text == "slow") {
		return tub::circulation_mode::slow;
	} else if (text == "fast") {
		return tub::circulation_mode::fast;
	} else {
		throw invalid_argument("invalid circulation mode");
	}
}

tub::heat_mode parse_heat_mode(string_view text)
{
	if (text == "standby") {
		return tub::heat_mode::standby;
	} else if (text == "ready") {
		return tub::heat_mode::ready;
	} else {
		throw invalid_argument("invalid heat mode");
	}
}

bool parse_boolean(string_view text)
{
	if (text == "on" || text == "1" || text == "true") {
		return true;
	}

	if (text == "off" || text == "0" || text == "false") {
		return false;
	}

	throw invalid_argument("invalid boolean");
}

std::chrono::seconds parse_time(string_view text)
{
	int result;
	if (from_chars(text.data(), text.data() + text.size(), result).ec == std::errc::invalid_argument) {
		throw invalid_argument("invalid number");
	}
	return std::chrono::seconds(result);
}

float parse_float(string_view text)
{
	// no from_chars for float?
	return (float)atof(text.data());
}

void print_usage(const char* prog)
{
	printf("usage: %s ( kill | status | set PROP VALUE )\n", prog);
}

void print_status(const tub::service::tub_status_data& status)
{
	printf("temp = %.2f, ", status.intake_temperature / 1000.0f);
	//printf("heater = %.2f, ", status.heater_temperature / 1000.0f);
	printf("timeout = %is, ", status.timeout_remaining);
	printf("heater = %s, ", status.flags & heater ? "ON" : "off");
	printf("flow = %s, ", status.flags & flow_switch ? "yes" : "NO");
	printf("circulation = %s, ",
		      !(status.flags & circulation_pump) ? "off" : 
		      status.flags & high_speed ? "RAPID" : "SLOW");

	printf("jets = %s", status.flags & jet_pumps ? "ON" : "off");
}

int main(int argc, char* argv[])
{
	if (argc < 2) {
		printf("not enough arguments\n");
		print_usage(argv[0]);
		return EXIT_FAILURE;
	}

	auto client = tub::service::client();

	string_view cmd(argv[1]);
	if (cmd == "kill") {
		client.kill_server();
	} else if (cmd == "status") {
		print_status(client.read_status());
		printf("\n");
	} else if (cmd == "set") {
		if (argc < 4) {
			printf("not enough arguments\n");
			print_usage(argv[0]);
			return EXIT_FAILURE;
		}

		string_view field = argv[2];
		string_view value = argv[3];

		if (field == "timeout") {
			client.set_timeout(parse_time(value));
		} else if (field == "standby_setpoint") {
			client.set_standby_setpoint(parse_float(value));
		} else if (field == "ready_setpoint") {
			client.set_ready_setpoint(parse_float(value));
		} else if (field == "circulation") {
			client.set_circulation_mode(parse_circulation_mode(value));
		} else if (field == "mode") {
			client.set_heat_mode(parse_heat_mode(value));
		} else if (field == "jets") {
			client.set_jet_mode(parse_boolean(value));
		}
	} else if (cmd == "watch") {
		string blank(88, ' ');
		
		while (true) {
			printf("\r%s\r", blank.data());
			print_status(client.read_status());
			fflush(stdout);
			this_thread::sleep_for(500ms);
		}
	}
}
