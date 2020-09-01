#pragma once
#include "hardware/unipi.h"

namespace tub
{
	class tub_sensors {
	public:
		tub_sensors(unipi& unipi);

		bool flow_detected() const;
		float temperature() const;

	private:
		unipi* upi;
	};
}
