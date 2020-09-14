#include "tub/logic_controller.h"

using namespace std;
using namespace tub;

namespace {
	static constexpr logic_controller::clock::time_point null_timeout = logic_controller::clock::time_point::max();
}

logic_controller::logic_controller(
		relay_controller& relays,
		tub_sensors& sensors,
		unipi_device& unipi) :
	relays(&relays),
	sensors(&sensors),
	unipi(&unipi),
	next_pump_timeout(null_timeout),
	pump_timeout(30min),
	status_change([](const char*) {})
{
}

float logic_controller::current_setpoint() const
{
	switch (heat_mode()) {
		case tub::heat_mode::ready:
			return ready_setpoint;

		case tub::heat_mode::standby:
		default:
			return standby_setpoint;
	}
}

void logic_controller::on_status_change(status_callback cb)
{
	status_change = move(cb);
}

void logic_controller::configure_pump_timeout(clock::duration timeout)
{
	if (timeout > 6h) {
		timeout = 6h;
	}

	if (timeout < 1min) {
		timeout = 1min;
	}

	if (timeout_pending()) {
		reset_timeout();
	}

	pump_timeout = timeout;
}

void logic_controller::configure_standby_setpoint(float value)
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

void logic_controller::configure_setpoint(float value)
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
	circulation = value;
	reset_timeout();
}

void logic_controller::change_heat_mode(heat_mode mode)
{
	heat = mode;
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
	return next_pump_timeout != null_timeout;
}

bool logic_controller::heat_required() const
{
	auto setpoint = heat == heat_mode::standby
		? standby_setpoint
		: ready_setpoint;

	return sensors->temperature() < setpoint;
}

void logic_controller::update()
{
	if (timeout_pending() && clock::now() >= next_pump_timeout) {
		status_change("pump timeout elapsed");

		// shut off pumps and lights after timeout elapses
		circulation = circulation_mode::none;
		jets_on = false;
		lights_on = false;

		next_pump_timeout = null_timeout;
	}

	if (heat_required() && !sensors->flow_detected()) {
		status_change("waiting for flow");
	}

	relays->activate_circulation_pump(heat_required() || circulation != circulation_mode::none);
	relays->activate_heater(heat_required() && sensors->flow_detected());
	relays->activate_high_speed(circulation == circulation_mode::fast);
	relays->activate_jets(jets_on);
	relays->activate_lights(lights_on);
}

void logic_controller::reset_timeout()
{
	next_pump_timeout = clock::now() + pump_timeout;
}
