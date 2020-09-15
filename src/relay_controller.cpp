#include "tub/controller/relay_controller.h"

using namespace tub;

namespace {
	constexpr int heater_relay = 0;
	constexpr int circulation_relay = 1;
	constexpr int speed_relay = 2;
	constexpr int jets_relay = 3;
	constexpr int lights_relay = 4;
}

relay_controller::relay_controller(unipi_device& device)
	: unipi(&device)
{
}

bool relay_controller::heater_active() const
{
	return unipi->relay_state(heater_relay);
}

bool relay_controller::circulation_active() const
{
	return unipi->relay_state(circulation_relay);
}

bool relay_controller::high_speed_active() const
{
	return !unipi->relay_state(speed_relay);
}

bool relay_controller::jets_active() const
{
	return unipi->relay_state(jets_relay);
}

bool relay_controller::lights_active() const
{
	return unipi->relay_state(lights_relay);
}

void relay_controller::activate_heater(bool value)
{
	unipi->activate_relay(heater_relay, value);
}

void relay_controller::activate_circulation_pump(bool value)
{
	unipi->activate_relay(circulation_relay, value);
}

void relay_controller::activate_high_speed(bool value)
{
	// we have this is wired the wrong way at the moment
	unipi->activate_relay(speed_relay, !value);
}

void relay_controller::activate_jets(bool value)
{
	unipi->activate_relay(jets_relay, value);
}

void relay_controller::activate_lights(bool value)
{
	unipi->activate_relay(lights_relay, value);
}
