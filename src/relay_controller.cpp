#include "tub/relay_controller.h"

using namespace tub;

relay_controller::relay_controller(unipi_device& device)
	: unipi(&device)
{
}

void relay_controller::activate_heater(bool value)
{
	unipi->activate_relay(0, value);
}

void relay_controller::activate_circulation_pump(bool value)
{
	unipi->activate_relay(1, value);
}

void relay_controller::activate_high_speed(bool value)
{
	unipi->activate_relay(2, value);
}

void relay_controller::activate_jets(bool value)
{
	unipi->activate_relay(3, value);
}

void relay_controller::activate_lights(bool value)
{
	unipi->activate_relay(4, value);
}
