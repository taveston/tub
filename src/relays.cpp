#include "tub/controller/relays.h"

using namespace tub;

namespace {
	constexpr int heater_relay = 0;
	constexpr int circulation_relay = 1;
	constexpr int speed_relay = 2;
	constexpr int jets_relay = 3;
	constexpr int lights_relay = 4;
}

relays::relays(unipi_device& device)
	: unipi(&device)
{
}

bool relays::heater_active() const
{
	return unipi->relay_state(heater_relay);
}

bool relays::circulation_active() const
{
	return unipi->relay_state(circulation_relay);
}

bool relays::high_speed_active() const
{
	return unipi->relay_state(speed_relay);
}

bool relays::jets_active() const
{
	return unipi->relay_state(jets_relay);
}

bool relays::lights_active() const
{
	return unipi->relay_state(lights_relay);
}

void relays::activate_heater(bool value)
{
	unipi->activate_relay(heater_relay, value);
}

void relays::activate_circulation_pump(bool value)
{
	unipi->activate_relay(circulation_relay, value);
}

void relays::activate_high_speed(bool value)
{
	unipi->activate_relay(speed_relay, value);
}

void relays::activate_jets(bool value)
{
	unipi->activate_relay(jets_relay, value);
}

void relays::activate_lights(bool value)
{
	unipi->activate_relay(lights_relay, value);
}
