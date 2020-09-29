#pragma once
#include <chrono>
#include <functional>

#include "controller_state.h"
#include "controller_config.h"
#include "user_controls.h"
#include "relays.h"
#include "sensors.h"
#include "config_storage.h"

namespace tub
{
	enum class notification_type : int {
		// A fault has occurred and can be read from the status mask.
		fault,

		// The control system is requesting heat.
		heat_requested,

		// The heater has been activated.
		heat_supplied,

		// The unit has reached its set point temperature.
		ready,

		// The manual activation time out period has elapsed.
		timeout,

		// The primary pump has been manually activated.
		pump_activation,

		// The jet pumps have been manually activated.
		jet_activation,
	};

	class controller {
	public:
		using status_callback = std::function<void(notification_type)>;

		controller(
				tub::relays& relays,
				tub::sensors& sensors,
				tub::config_storage& store);

		~controller();

		// Gets the current configuration.
		const controller_config& configuration() const noexcept;

		// Gets the current control settings.
		const user_controls& controls() const noexcept;

		// Gets the controller input state at the last update cycle.
		const controller_input_state& inputs() const noexcept;

		// Gets the controller output state at the last update cycle.
		const controller_output_state& outputs() const noexcept;

		// Gets the current controller timer state.
		controller_timer_state timers() const noexcept;

		// Modify the permanent configuration settings.
		void configure(controller_config config) noexcept;

		// Set the current control state.
		void control(user_controls controls) noexcept;

		// Subscribe to status updates
		void subscribe(status_callback callback) noexcept;

		void update();

	private:
		void send_notifications(const controller_output_state& new_state) const;
		void notify(notification_type status) const;

		void commit_update(const controller_output_state& new_state, std::chrono::steady_clock::time_point time);
		void update_relays();
		void reset_timeout() noexcept;
		void clear_timeout() noexcept;
		void check_timeout(int);
        void prepare_filtration_job();

		status_callback _status_change;
		relays* _relays;
		sensors* _sensors;
		config_storage* _store;

		user_controls _controls;
		controller_config _config;
		controller_input_state _inputs;
		controller_output_state _outputs;
		controller_timer_state _timers;
	};
}
