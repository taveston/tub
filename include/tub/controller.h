#pragma once
#include <chrono>
#include <functional>
#include <optional>

#include "state.h"
#include "relay_controller.h"
#include "tub_sensors.h"

namespace tub
{
	class controller {
	public:
		using status_callback = std::function<void(notification_type)>;

		controller(relay_controller& relays, tub_sensors& sensors);

		// Gets the current configuration.
		tub_config configuration() const noexcept;

		// Gets the current control settings.
		tub_controls controls() const noexcept;

		// Gets the controller status at the last update cycle.
		controller_status status() const noexcept;

		// Modify the permanent configuration settings.
		void configure(tub_config config) noexcept;

		// Set the current control state.
		void control(tub_controls controls) noexcept;

		// Subscribe to status updates
		void subscribe(status_callback callback) noexcept;

		void update();

	private:
		void send_notifications(const controler_output_state& new_state) const;
		void notify(notification_type status) const;

		void commit_update(const controler_output_state& new_state);
		void update_relays();
		void reset_timeout() noexcept;
		void clear_timeout() noexcept;
		void check_timeout();

		status_callback _status_change;
		relays* _relays;
		sensors* _sensors;

		tub_controls _controls = default_controls();
		tub_config _config = default_configuration();
		controller_input_state _inputs;
		controller_output_state _outputs;
		controller_timer_state _timers;
	};
}
