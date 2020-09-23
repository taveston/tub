#pragma once
#include <array>
#include <optional>
#include <cstdint>

#include "gpio.h"
#include "mcp3422.h"
#include "mcp23008.h"
#include "eeprom_24c02c.h"

namespace tub::hardware
{
	constexpr int unipi_all = -1;

	/**
	 *	Provides direct access to the devices connected through the UniPi add-on board.
	 */
	class unipi {
	public:
		unipi();

		/**
		 *  Returns the number of available digital inputs.
		 */
		int digital_input_count() const noexcept;

		/**
		 * Returns the number of available digital outputs.
		 */
		int analogue_input_count() const noexcept;

		/**
		 * Returns the number of connected relays.
		 */
		int relay_count() const noexcept;

		/**
		 *	Returns the state of the digital input `index`. Digital inputs must be enabled before
		 *	they can be read by calling `unipi::configure_digital_input`
		 */
		bool digital_input(int index) const noexcept;

		/**
		 *  Returns the current voltage reading of the analogue input at `index`. Analogue inputs must
		 *  be enabled before they can be read by calling `unipi::configure_analogue_input`.
		 */
		float analogue_input(int index) const noexcept;

		/**
		 *	Returns the current state of a relay.
		 */
		bool relay_state(int index) const noexcept;

		/**
		 *	Sets the state of the relay at `index` to `value`. If `index` is `unipi_all`, the state
		 *	will be applied to all available relays.
		 */
		void activate_relay(int index, bool value) noexcept;

		/**
		 *	Enables or disables the digital input at `index`.
		 */
		void configure_digital_input(int index, bool enabled) noexcept;

		/**
		 *	Configures the parameters of the analogue input at `index`. If `index` is `unipi_all` the
		 *	parameters will be applied to all available inputs.
		 */
		void configure_analogue_input(
				int index,
				bool enabled,
				mcp3422_precision precision = mcp3422_precision::precision_16bit,
				mcp3422_gain gain = mcp3422_gain::x1) noexcept;

		/**
		 *	Synchronise the current device state with the object. This should be called before
		 *	observing inputs, and to commit changes to outputs.
		 */
        void sync();
		void sync_inputs();
		void sync_outputs();

		void write_eeprom(std::uint_fast8_t offset, const std::uint8_t* buffer_start, std::uint_fast8_t length);
		void read_eeprom(std::uint_fast8_t offset, std::uint8_t* buffer_start, std::uint_fast8_t length);

	private:
		void sync_digital_inputs();

		void sync_analogue_inputs();

		void sync_relays();

		std::optional<int> read_pending_analogue_input();

		struct unipi_analogue_input {
			float value = 0.0f;
			float coefficient = 0.0f;
			bool active = false;
			bool pending = false;
			mcp3422_config config;
		};

		struct unipi_digital_input {
			int gpio = -1;
			bool active = false;
			bool configured = false;
			bool value = false;
		};

		int active_analogue_inputs = 0;
		std::array<unipi_analogue_input, 2> analogue_inputs;
		std::array<unipi_digital_input, 12> digital_inputs;
		pigpio gpio;
		mcp3422 adc = mcp3422(1, 0x68);
		eeprom_24c02c rom = eeprom_24c02c(1, 0x50);
		mcp23008 relays = mcp23008(1, 0x20);
		mcp23008_pin active_outputs = mcp23008_pin::none;
	};
}
