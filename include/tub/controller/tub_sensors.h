#pragma once
#include <deque>
#include "tub/hardware/unipi_device.h"

namespace tub
{
	class tub_sensors {
	public:
		tub_sensors(unipi_device& unipi);

		bool ready() const;
		bool flow_detected() const;
		float temperature() const;
		void sample();

	private:
		static constexpr int max_samples = 16;

		unipi_device* unipi;
		float temp_readings[max_samples];
		bool flow_readings[max_samples];
		int sample_index = 0;
		bool flow_value = false;
		float temp_value = 0.0f;
	};
}
