#pragma once
#include <chrono>
#include <functional>
#include <optional>

#include "constants.h"
#include "relay_controller.h"
#include "tub_sensors.h"

namespace tub
{
	class logic_controller {
	public:
		using clock = std::chrono::steady_clock;
		using status_callback = std::function<void(const char*)>;

		logic_controller(
				relay_controller& relays,
				tub_sensors& sensors,
				unipi_device& unipi);

		float current_setpoint() const;

		std::optional<clock::duration> time_remaining() const;

		void set_pump_timeout(clock::duration timeout);
		void set_standby_setpoint(float value);
		void set_ready_setpoint(float value);
		void set_circulation_mode(circulation_mode mode);
		void set_heat_mode(heat_mode mode);
		void set_jets_active(bool value);
		void set_lights_active(bool value);

		void on_status_change(status_callback callback);
		void update();

	private:
		bool heat_required() const;
		bool timeout_pending() const;
		void reset_timeout();

		relay_controller* relays;
		tub_sensors* sensors;
		unipi_device* unipi;
		float standby_setpoint = 10.0f;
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
