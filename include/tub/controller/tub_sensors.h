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
		void update();

	private:
		unipi_device* unipi;
		std::deque<float> temp_readings;
		std::deque<bool> flow_readings;
		bool flow_value = false;
		float temp_value = 0.0f;
	};
}
