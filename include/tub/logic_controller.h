#pragma once
#include <chrono>
#include <optional>

#include "relay_controller.h"
#include "tub_sensors.h"

namespace tub
{
	enum class circulation_mode {
		none = 0,
		slow,
		fast
	};

	enum class heat_mode {
		standby = 0,
		ready
	};

	constexpr float minimum_temperature() { return 6; }
	constexpr float maximum_temperature() { return 40; }

	class logic_controller {
	public:
		using clock = chrono::steady_clock;

		logic_controller(
				relay_control& relays.
				tub_sensors& sensors);

		bool configure_pump_timeout(clock::duration timeout);
		bool configure_standby_setpoint(float value);
		bool configure_setpoint(float value);

		void change_circulation_mode(circulation_mode mode);
		void change_heat_mode(heat_mode mode);
		void activate_jets(bool value);
		void activate_lights(bool value);

		void update();

	private:
		bool heat_required() const;
		bool timeout_pending() const;
		void reset_timeout();

		static constexpr null_timout = clock::time_point::max();

		relay_controller* relays;
		sensors* sensors;
		float standby_setpoint = 10.0f;
		float ready_setpoint = 38.0f;
		circulation_mode circulation_mode = circulation_mode::none;
		heat_mode heat_mode = heat_mode::standby;
		bool jets_on = false;
		bool lights_on = false;
		clock::time_point next_pump_timeout = null_timeout;
		clock::duration pump_timeout;
	};
}
