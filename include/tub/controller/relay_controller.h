#pragma once
#include "tub/hardware/unipi_device.h"

namespace tub
{
	/**
	 * Provides direct control over the hot tub relays, which control the on-off state of the
	 * heater, pumps and other devices.
	 */
	class relay_controller {
	public:
		relay_controller(unipi_device& unipi);

		bool heater_active() const;
		bool circulation_active() const;
		bool high_speed_active() const;
		bool jets_active() const;
		bool lights_active() const;

		void activate_heater(bool value);
		void activate_circulation_pump(bool value);
		void activate_high_speed(bool value);
		void activate_jets(bool value);
		void activate_lights(bool value);

	private:
		unipi_device* unipi;
	};
}
