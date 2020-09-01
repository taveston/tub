#include "tub/tub_sensors.h"

using namespace tub;

tub_sensors::tub_sensors(unipi& unipi)
	: unipi(&unipi)
{
}

bool flow_detected() const
{
	return unipi->digital_input(0);
}

float temperature() const
{
	float voltage = unipi->digital_input(0);
	return 0;
}
