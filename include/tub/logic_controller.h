#pragma once
#include <chrono>
#include <functional>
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
		using clock = std::chrono::steady_clock;
		using status_callback = std::function<void(const char*)>;

		logic_controller(
				relay_controller& relays,
				tub_sensors& sensors,
				unipi_device& unipi);

		float current_setpoint() const;

		void configure_pump_timeout(clock::duration timeout);
		void configure_standby_setpoint(float value);
		void configure_setpoint(float value);
		void change_circulation_mode(circulation_mode mode);
		void change_heat_mode(heat_mode mode);
		void activate_jets(bool value);
		void activate_lights(bool value);
		void on_status_change(status_callback callback);
		void update();
		
		bool heat_required() const;
	private:
		bool timeout_pending() const;
		void reset_timeout();

		relay_controller* relays;
		tub_sensors* sensors;
		unipi_device* unipi;
		float standby_setpoint = 12.0f;
		float ready_setpoint = 38.0f;
		circulation_mode circulation = circulation_mode::none;
		heat_mode heat = heat_mode::standby;
		bool jets_on = false;
		bool lights_on = false;
		clock::time_point next_pump_timeout;
		clock::duration pump_timeout;
		status_callback status_change;
	};
}
