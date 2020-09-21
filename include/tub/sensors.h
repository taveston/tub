#pragma once
#include <deque>
#include "tub/hardware/unipi_device.h"

namespace tub
{
	class sensors {
	public:
		sensors(hardware::unipi_device& unipi);

		bool ready() const;
		bool flow_detected() const;
		float water_temperature() const;
        float heater_temperature() const;
        float temp_sensor_voltage() const;
        float overheat_sensor_voltage() const;

		void sample();

	private:
		static constexpr int max_samples = 16;

		hardware::unipi_device* unipi;
		float temp_readings[max_samples];
		float overheat_readings[max_samples];
		bool flow_readings[max_samples];
		int sample_index = 0;
	};
}
