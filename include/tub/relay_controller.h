#pragma once
#include "hardware/unipi.h"

namespace tub
{
	/**
	 * Provides direct control over the hot tub relays, which control the on-off state of the
	 * heater, pumps and other devices.
	 */
	class relay_controller {
	public:
		relay_controller(unipi& upi);

		void activate_heater(bool value);
		void activate_circulation_pump(bool value);
		void activate_high_speed(bool value);
		void activate_jets(bool value);
		void activate_lights(bool value);

	private:
		unipi* unipi;
	};
}
