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
		using status_callback = std::function<void(status_code)>;

		logic_controller(relay_controller& relays, tub_sensors& sensors);

        tub_config configuration() const noexcept;

        tub_status status() const noexcept;

        tub_control controls() const noexcept;

        // Modify the permanent configuration settings.
        void configure(tub_config config) noexcept;

        // Set the current control state.
        void control(tub_controls controls) noexcept;

		void subscribe(status_callback callback) noexcept;

		void update();

	private:
        void send_notifications(const tub_status& old_state, const tub_status& new_state) const;
        void notify(notification_type status) const;

        void commit_update(tub_status new_state);
        void set_outputs();
		void reset_timeout() noexcept;
		void clear_timeout() noexcept;
        void check_timeout() noexcept;

		relay_controller* _relays;
		tub_sensors* _sensors;
        tub_control _controls;
        tub_status _status;
        tub_config _config;
		status_callback _status_change;
	};
}
