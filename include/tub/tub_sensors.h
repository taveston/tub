#pragma once
#include "hardware/unipi_device.h"

namespace tub
{
	class tub_sensors {
	public:
		tub_sensors(unipi_device& unipi);

		bool flow_detected() const;
		float temperature() const;

	private:
		unipi_device* unipi;
	};
}
