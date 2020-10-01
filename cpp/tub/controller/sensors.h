#pragma once
#include <deque>
#include "tub/hardware/unipi.h"

namespace tub
{
	class sensors {
	public:
		sensors(hardware::unipi& unipi);

		bool ready() const;
		bool flow_detected() const;
		float water_temperature() const;
        float heater_temperature() const;
        float temp_sensor_voltage() const;
        float overheat_sensor_voltage() const;

		void sample();

	private:
		static constexpr int minimum_sample_count = 64;
		static constexpr int scalar_sample_count = 64;
		static constexpr int binary_sample_count = 16;

		hardware::unipi* unipi;
		float temp_readings[scalar_sample_count];
		float overheat_readings[scalar_sample_count];
		bool flow_readings[binary_sample_count];
		int sample_index = 0;
	};
}
