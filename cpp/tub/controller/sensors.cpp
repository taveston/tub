#include "sensors.h"
#include <algorithm>
#include <numeric>
#include <cmath>
#include <limits>
#include <iterator>

using namespace tub;
using namespace tub::hardware;
using namespace std;

namespace {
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

	constexpr float temp_from_resistance(float thermistor_resistance, float b = 3455.0f)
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
		float result = b / log(thermistor_resistance / (r0 * exp(-b / t0)));
		return kelvin_to_celsius(result);
	}

    template <class T>
    T average(const T* first, const T* last)
    {
        T total = accumulate(first, last, T{});
        auto count = distance(first, last);
        return total / count;
    }

    float temp_from_voltage(float voltage, float b = 3455.0f)
    {
        float resistance = resistance_from_voltage(voltage);
        return temp_from_resistance(resistance, b);
    }

	// Even after smoothing, there is too much noise in the less signifcant bits to be useful.
	float reduce_precision(float value, int bits)
	{
		int exp;
		frexp(value, &exp);
		exp = bits - exp;

		return ldexp(trunc(ldexp(value, exp)), -exp);
	}
}

sensors::sensors(hardware::unipi& unipi) :
	unipi(&unipi)
{
	unipi.configure_digital_input(0, true);
	unipi.configure_analogue_input(0, true, mcp3422_precision::precision_16bit);
	unipi.configure_analogue_input(1, true, mcp3422_precision::precision_16bit);

	fill(begin(flow_readings), end(flow_readings), false);
	fill(begin(temp_readings), end(temp_readings), 0.0f);
	fill(begin(overheat_readings), end(overheat_readings), 0.0f);
}

bool sensors::ready() const
{
	return sample_index >= max(scalar_sample_count, minimum_sample_count);
}

bool sensors::flow_detected() const
{
	return ready() && count(begin(flow_readings), end(flow_readings), true) >= max(binary_sample_count / 2, 1);
}

float sensors::water_temperature() const
{
	return ready() ? temp_from_voltage(temp_sensor_voltage(), 4200)  : 0.0f;
}

float sensors::heater_temperature() const
{
	return ready() ? temp_from_voltage(overheat_sensor_voltage(), 3490) : 0.0f;
}

float sensors::temp_sensor_voltage() const
{
	return ready() ? reduce_precision(average(begin(temp_readings), end(temp_readings)), 15) : 0.0f;
}

float sensors::overheat_sensor_voltage() const
{
	return ready() ? reduce_precision(average(begin(overheat_readings), end(overheat_readings)), 15) : 0.0f;
}

void sensors::sample()
{
	flow_readings[sample_index % binary_sample_count] = unipi->digital_input(0);
	temp_readings[sample_index % scalar_sample_count] = unipi->analogue_input(0);
	overheat_readings[sample_index % scalar_sample_count] = unipi->analogue_input(1);
	++sample_index;
}
