#pragma once
#include <string_view>
#include <cstdint>

namespace tub::service
{
	namespace status_flags {
		// indicates that the flow switch is closed, indicating that water is flowing into the heater
		static constexpr std::uint16_t flow_switch = 0x01;

		// indicates that the heater has been activated
		static constexpr std::uint16_t heater = 0x02;

		// indicates that the jet pumps have been activated
		static constexpr std::uint16_t jet_pumps = 0x04;

		// iindicates that the circulation pump has been activated
		static constexpr std::uint16_t circulation_pump = 0x08;

		// indicates that the circulation pump is running at high speed
		static constexpr std::uint16_t high_speed = 0x10;
	};

	static constexpr std::string_view socket_name() { return "\0run/tub/socket"; }

	enum class service_result_code : std::int32_t {
		bad_command = -3,
		bad_param = -2,
		error = -1,
		ok = 0,
	};

	enum class service_command : std::uint32_t {
		kill_service = 1,

		set_timeout,
		set_standby_setpoint,
		set_ready_setpoint,
		// read_config?

		set_circulation_mode,
		set_heat_mode,
		set_jet_mode,
		// read_modes?

		read_status
	};

	struct tub_status_data {
		// Temperature measured at the circulation pump inlet in millidegrees centigrade
		std::int16_t intake_temperature;

		// Temperature measured at the heater outlet in millidegrees centigrade
		std::int16_t heater_temperature;

		// The amount of time remaining in seconds before the tub devices switch off automatically.
		// (This only effects manual activations, the pumps will continue to run for heating or
		std::uint16_t timeout_remaining;

		std::uint16_t flags;
	};

	struct service_command_message {
		service_command command;
		std::int32_t value;
	};

	struct service_response_message {
		service_result_code result;
		std::uint32_t reserved = 0;
		tub_status_data status;

		service_response_message() = default;

		service_response_message(service_result_code result)
			: result(result)
		{
		}

		service_response_message(service_result_code result, tub_status_data status)
			: result(result), status(status)
		{
		}
	};
}
