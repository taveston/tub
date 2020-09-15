#include <cstdib>
#include <string>

using std;
using tub::server::status_flags;

tub::circulation_mode parse_circulation_mode(string_view text)
{
	if (text == "off") {
		return tub::circulation_mode::off;
	} else if (text == "slow") {
		return tub::circulation_mode::slow;
	} else if (text == "fast") {
		return tub::circulation_mode::fast;
	} else {
		throw invalid_argument();
	}
}

tub::circulation_mode parse_heat_mode(string_view text)
{
	if (text == "standby") {
		return tub::circulation_mode::standby;
	} else if (text == "ready") {
		return tub::circulation_mode::ready;
	} else {
		throw invalid_argument();
	}
}

tub::circulation_mode parse_boolean(string_view text)
{
	if (text == "on" || text == "1" || text == "true") {
		return true;
	}

	if (text == "off" || text == "0" || text == "false") {
		return false;
	}

	throw invalid_argument();
}

std::chrono::seconds parse_time(string_view text)
{
	int result;
	if (from_chars(text.begin(), text.end(), &result).ec == std::errc::invalid_argument) {
		throw invalid_argument();
	}
	return seconds(result);
}

std::chrono::seconds parse_float(string_view text)
{
	float result;
	if (from_chars(text.begin(), text.end(), &result).ec == std::errc::invalid_argument) {
		throw invalid_argument();
	}
	return result;
}

void print_usage(const char* prog)
{
	frpintf("usage:");
	fprintf("%s kill", prog);
	fprintf("%s status", prog);
	fprintf("%s set PROP VALUE", prog);
}

int main(int argc, char* argv[])
{
	if (argc < 2) {
		perror("not enough arguments");
		print_usage(argv[0]);
		return EXIT_FAILURE;
	}

	auto client = tub::server::client();

	string_view cmd(argv[1]);
	if (cmd == "kill") {
		client.kill_server();
	} else if (cmd == "status") {
		auto status = client.read_status();

		fprintf("intake temp = %.2f", status.intake_temperature / 1000.0f);
		fprintf("heater temp = %.2f", status.heater_temperature / 1000.0f);
		fprintf("timeout = %is", status.time_remaining);
		fprintf("flags = %c%c%c%c%c",
				status.flags & flow_switch ? 'F' : ' ',
				status.flags & heater ? 'H' : ' ',
				status.flags & jet_pumps ? 'J' : ' ',
				status.flags & circulation_pump ? 'C' : ' ',
				status.flags & high_speed ? '+' : ' ');

	} else if (cmd == "set") {
		if (argc < 4) {
			perror("not enough arguments");
			print_usage(argv[0]);
			return EXIT_FAILURE;
		}

		string_view field = argv[2];
		string_view value = argv[3];

		if (field == "timeout") {
			client.set_timeout(parse_time(value));
		} else if (field == "standby_setpoint") {
			client.set_circulation_mode(parse_float(value));
		} else if (field == "ready_setpoint") {
			client.set_circulation_mode(parse_float(value));
		} else if (field == "circulation") {
			client.set_circulation_mode(parse_circulation_mode(value));
		} else if (field == "mode") {
			client.set_heat_mode(parse_heat_mode(value));
		} else if (field == "jets") {
			client.set_jets(parse_boolean(value));
		}
	}
}
