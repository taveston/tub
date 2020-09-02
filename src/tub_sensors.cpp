#include "tub/tub_sensors.h"
#include <algorithm>
#include <numeric>

using namespace tub;
using namespace std;

namespace {
	static constexpr int sensor_samples = 100;
}

tub_sensors::tub_sensors(unipi_device& unipi) : 
	unipi(&unipi),
       	temp_readings(sensor_samples, 0.0f),
	flow_readings(sensor_samples, false)
{
	unipi.configure_digital_input(0, true);
	unipi.configure_analogue_input(0, true);
}

bool tub_sensors::flow_detected() const
{
	return flow_value;
}

float tub_sensors::temperature() const
{
	return temp_value;
}

void tub_sensors::update()
{
	flow_readings.pop_front();
	flow_readings.push_back(unipi->digital_input(0));
	flow_value = count(flow_readings.begin(), flow_readings.end(), true) > max(sensor_samples / 2, 1);

	temp_readings.pop_front();
	temp_readings.push_back(unipi->analogue_input(0));
	temp_value = accumulate(temp_readings.begin(), temp_readings.end(), 0.0f) /  sensor_samples;
}
