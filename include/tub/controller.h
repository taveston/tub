#pragma once
#include <chrono>
#include <functional>
#include <optional>

#include "state.h"
#include "relays.h"
#include "sensors.h"

namespace tub
{
	class controller {
	public:
		using status_callback = std::function<void(notification_type)>;

		controller(tub::relays& relays, tub::sensors& sensors);
		~controller();

		// Gets the current configuration.
		const tub_config& configuration() const noexcept;

		// Gets the current control settings.
		const tub_controls& controls() const noexcept;

		// Gets the controller input state at the last update cycle.
		const controller_input_state& inputs() const noexcept;

		// Gets the controller output state at the last update cycle.
		const controller_output_state& outputs() const noexcept;

		// Gets the current controller timer state.
		controller_timer_state timers() const noexcept;

		// Modify the permanent configuration settings.
		void configure(tub_config config) noexcept;

		// Set the current control state.
		void control(tub_controls controls) noexcept;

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
