#include "tub/hardware/relay_controller.h"

using namespace tub;

relay_controller::relay_controller(unipi& device)
	: unipi(&device)
{
}

void activate_heater(bool value)
{
	unipi->activate_relay(0, value);
}

void activate_circulation_pump(bool value)
{
	unipi->activate_relay(1, value);
}

void activate_high_speed(bool value)
{
	unipi->activate_relay(2, value);
}

void activate_jets(bool value)
{
	unipi->activate_relay(3, value);
}

void activate_lights(bool value)
{
	unipi->activate_relay(4, value);
}
