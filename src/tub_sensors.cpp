#include "tub/tub_sensors.h"

using namespace tub;

tub_sensors::tub_sensors(unipi_device& unipi)
	: unipi(&unipi)
{
}

bool tub_sensors::flow_detected() const
{
	return unipi->digital_input(0);
}

float tub_sensors::temperature() const
{
	return unipi->digital_input(0);
}
