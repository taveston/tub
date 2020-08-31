#pragma once
#include <array>
#include <optional>
#include <cstdint>

#include "gpio_scope.h"
#include "mcp3422.h"
#include "mcp23008.h"
#include "eeprom_24c02c.h"

namespace tub
{
	struct unipi_analog_input {
		float value = 0.0f;
		float coefficient = 0.0f;
		bool active = false;
		bool pending = false;
		mcp3422_config config;
	};

	struct unipi_digital_input {
		int gpio = -1;
		bool value = false;
		bool active = false;
	};

	constexpr int unipi_all = -1;

	class unipi {
	public:
		unipi();

		void configure_digital_input(int index, bool active);

		void configure_analog_input(
				int index,
				bool enabled,
				mcp3422_precision precision = mcp3422_precision::precision_16bit,
				mcp3422_gain gain = mcp3422_gain::x1);

		bool digital_input(int index) const;

		float analog_input(int index) const;

		int digital_input_count() const;

		int analog_input_count() const;

		bool digital_output(int index);

		void set_digital_output(int index, bool value);

		void sync();

	private:
		void sync_digital_inputs();

		void sync_analog_inputs();

		void sync_digital_outputs();

		std::optional<int> read_pending_analog_input();

		int active_analog_inputs = 0;
		std::array<unipi_analog_input, 2> analog_inputs;
		std::array<unipi_digital_input, 14> digital_inputs;
		gpio_scope scope;
		mcp3422 adc = mcp3422(0x68);
		eeprom_24c02c rom = eeprom_24c02c(0x50);
		mcp23008 relays = mcp23008(0x20); 
		mcp23008_pin active_outputs = mcp23008_pin::none;
	};
}
