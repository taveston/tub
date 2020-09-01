#include "tub/logic_controller.h"

using namespace std;
using namespace tub;

logic_controller::logic_controller(
		relay_control& relays.
		sensors& sensors) :
	relays(&relays),
	sensors(&sensors),
	pump_timeout(30m)
{
}

bool logic_controller::configure_pump_timeout(clock::duration timeout)
{
	if (timeout > 6h) {
		timeout = 6h;
	}

	if (timeout < 1m) {
		timeout = 1m;
	}

	if (timeout_pending()) {
		reset_timeout();
	}

	pump_timeout = timeout;
}

bool logic_controller::configure_standby_setpoint(float value)
{
	if (value < minimum_temperature()) {
		value = minimum_temperature();
	}

	if (value > maximum_temperature()) {
		value = maximum_temperature();
	}

	if (timeout_pending()) {
		reset_timeout();
	}

	standby_setpoint = value;
}

bool logic_controller::configure_setpoint(float value)
{
	if (value < minimum_temperature()) {
		value = minimum_temperature();
	}

	if (value > maximum_temperature()) {
		value = maximum_temperature();
	}

	if (timeout_pending()) {
		reset_timeout();
	}

	ready_setpoint = value;
}

void logic_controller::change_circulation_mode(circulation_mode value)
{
	circulation_mode = value;
	reset_timeout();
}

void logic_controller::change_heat_mode(heat_mode mode)
{
	heat_mode = value;
	reset_timeout();
}

void logic_controller::activate_jets(bool value)
{
	jets_on = value;
	reset_timeout();
}

void logic_controller::activate_lights(bool value)
{
	lights_on = value;
	reset_timeout();
}

bool logic_controller::timeout_pending() const
{
	return next_pump_timeout != null_timout;
}

bool logic_controller::heat_required()
{
	auto setpoint = heat_mode == heat_mode::standby
		? standby_setpoint
		: ready_setpoint;

	return sensors->temperature() < setpoint;
}

void logic_controller::update()
{
	if (timeout_pending() && clock::now() >= next_pump_timeout) {
		// shut off pumps and lights after timeout elapses
		circulation_mode = circulation_mode::none;
		jets_on = false;
		lights_on = false;

		next_timeout = null_timout;
	}

	relays->circulation_pump(heat_required() || circulation_mode != circulation_mode::none);
	relays->heater(sensors->flow_detected() && heat_required());
	relays->high_speed(circulation_mode == circulation_mode::fast);
	relays->jets(jets_on);
	relays->lights(lights_on);
}

void logic_controller::reset_timeout()
{
	next_pump_timeout = clock::now() + pump_timeout;
}
