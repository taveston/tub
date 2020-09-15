#include "tub/controller/tub_sensors.h"
#include <algorithm>
#include <numeric>
#include <cmath>
#include <limits>

using namespace tub;
using namespace std;

namespace {
	static constexpr int sensor_samples = 100;

	// According to a very sketchy schematic on the UniPi web site there is an internal resistor
	// network connecting the analogue input terminals. We use this to derive the thermometer
	// resistance from the voltage.
	//
	// [https://kb.unipi.technology/_media/files:products:unipi1:unipi_1_resistance_reading.pdf]
	//
	// We can add a resistor R₀ to keep the input voltage within the voltage limits. Smaller valued
	// resistors will reduce the voltage across the terminals further but reduce the sensor
	// resolution. If our sensor never drops below 2.5 kΩ, we might not need a resistor here. (It
	// might be within the range of the sensor but if the water temperature reaches 65°C the tub
	// will be more usefull for cooking than bathing.) Much depends on the characteristics of the
	// sensor however, which are a mystery.
	//
	//   +12V |---[ Rₜ ]---o----------[ R₀ ]--------o
	//                     |                        |
	//                    AI1+                     AI1-
	//                     |                        |
	//                      ---[ 10k ]--o--[ 2k2 ]--o-------| GND
	//                                  |
	//                                 ADC
	//
	constexpr float resistance_from_voltage(
			float measured_voltage,
			float divider_resistance = std::numeric_limits<float>::infinity())
	{
		constexpr float source_voltage = 12;
		constexpr float internal_resistance = 12'200;

		float total_resistance = internal_resistance;

		// Ignore the divider if it is too strong to make a difference
		if (internal_resistance * 1E3 > divider_resistance) {
			// The combined resistance over the terminals is:
			//
			//          Rₓ  = R₀ × R₁ / R₀ + R₁
			//
			total_resistance =
				(divider_resistance * internal_resistance) / (divider_resistance + internal_resistance);
		}

		// So, to measure the thermistor resistance Rₜ:
		//
		//           Vₘ = Vₛ × (Rₓ / (Rₜ + Rₓ))
		//           Rₜ = (Rₓ × (Vₛ - Vₘ)) / Vₘ
		//
		return (total_resistance * (source_voltage - measured_voltage)) / measured_voltage;
	}

	constexpr float celsius_to_kelvin(float value)
	{
		return value + 273.15;
	}

	constexpr float kelvin_to_celsius(float value)
	{
		return value - celsius_to_kelvin(0);
	}

	constexpr float temp_from_resistance(float thermistor_resistance)
	{
		// No idea what the specifications of the thermistor are so some wild assumptions are made
		// here. Online sources suggest spa sensors should have a resistance of 10kΩ at 25°C, so we
		// can plug this into the Steinhart-Hart "B parameter" equation.
		//
		// The beta constant can be estimated from a pair of high and low temperature/resistance
		// readings:
		//
		//   b = ln(R₀ / R₁) / (1/T₀ - 1/T₁)
		//
		constexpr float r0 = 10'000;
		constexpr float t0 = celsius_to_kelvin(25);
		constexpr float b = 3455.0f;
		float result = b / log(thermistor_resistance / (r0 * exp(-b / t0)));
		return kelvin_to_celsius(result);
	}
}

tub_sensors::tub_sensors(unipi_device& unipi) :
	unipi(&unipi)
{
	unipi.configure_digital_input(0, true);
	unipi.configure_analogue_input(0, true, mcp3422_precision::precision_18bit);
}

bool tub_sensors::ready() const
{
	return flow_readings.size() >= sensor_samples && temp_readings.size() >= sensor_samples;
}

bool tub_sensors::flow_detected() const
{
	return ready() && flow_value;
}

float tub_sensors::temperature() const
{
	return ready() ? temp_value : 0.0f;
}

void tub_sensors::update()
{
	if (flow_readings.size() >= sensor_samples) {
		flow_readings.pop_front();
	}

	flow_readings.push_back(unipi->digital_input(0));
	flow_value = count(flow_readings.begin(), flow_readings.end(), true) > max(static_cast<int>(flow_readings.size()) / 2, 1);

	if (temp_readings.size() >= sensor_samples) {
		temp_readings.pop_front();
	}

	temp_readings.push_back(unipi->analogue_input(0));
	float input_voltage = accumulate(temp_readings.begin(), temp_readings.end(), 0.0f) /  temp_readings.size();

	temp_value = temp_from_resistance(resistance_from_voltage(input_voltage));
}
