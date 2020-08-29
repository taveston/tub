#pragma once
#include <array>
#include <optional>
#include <cstdint>

#include <pigpio.h>

#include "gpio_scope.h"
#include "mcp3422.h"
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
		int gpio;
		bool value;
		bool active;
	};

	constexpr int unipi_all = -1;

	class unipi {
	public:
		unipi()
		{
			// read AI coefficents from ROM
			analog_inputs[0].coefficient = rom.read_float(0xf0);
			analog_inputs[1].coefficient = rom.read_float(0xf4);
			std::cout << "AI1 k = " << analog_inputs[0].coefficient << std::endl;
			std::cout << "AI2 k = " << analog_inputs[1].coefficient << std::endl;
		}

		void configure_digital_input(int index, bool active)
		{
			if (index == unipi_all) {
				for (int i = 0; i < digital_input_count(); ++i) {
					configure_digital_input(i, active);
				}
			} else if (index >= 0 && index < digital_input_count()) {
				auto& input = digital_inputs[index];
				input.active = active;
				input.value = false;

				if (input.active) {
					gpioSetMode(input.gpio, PI_INPUT);
					gpioSetPullUpDown(input.gpio, PI_PUD_UP);
				}
			}
		}

		void configure_analog_input(
				int index,
				bool enabled,
				mcp3422_precision precision = mcp3422_precision::precision_16bit,
				mcp3422_gain gain = mcp3422_gain::x1)
		{
			if (index == unipi_all) {
				for (int i = 0; i < analog_input_count(); ++i) {
					configure_analog_input(i, enabled);
				}
				return;
			} else if (index < 0 || index >= analog_input_count()) {
				return;
			}

			auto config = mcp3422_config();
			switch (index) {
				case 1:
					config.channel = mcp3422_channel::channel_2;
					break;

				case 0:
				default:
					config.channel = mcp3422_channel::channel_1;
					break;
			}

			config.precision = precision;
			config.gain = gain;
			config.ready = mcp3422_ready_state::initiate_conversion;
			config.conversion_mode = mcp3422_conversion_mode::one_shot;

			auto& input = analog_inputs[index];

			if (!input.active && enabled) {
				++active_analog_inputs;
			} else if (input.active && !enabled) {
				--active_analog_inputs;
			}

			input.active = enabled;
			input.pending = false;
			input.config = config;
			input.value = 0.0f;
		}

		bool digital_input(int index) const
		{
			return index > 0 && index <= digital_input_count() && digital_inputs[index].value;
		}

		float analog_input(int index) const
		{
			return index > 0 && index <= analog_input_count() && analog_inputs[index].value;
		}

		int digital_input_count() const
		{
			return static_cast<int>(digital_inputs.size());
		}

		int analog_input_count() const
		{
			return static_cast<int>(analog_inputs.size());
		}

		void sync()
		{
			sync_digital_inputs();
			sync_analog_inputs();
		}

	private:
		void sync_digital_inputs()
		{
			std::uint32_t bits = gpioRead_Bits_0_31();

			for (auto& input : digital_inputs) {
				if (input.active) {
					input.value = (bits & (1 << input.gpio)) == 0;
				}
			}
		}

		void sync_analog_inputs()
		{
			if (active_analog_inputs > 0) {
				auto next_index = read_pending_analog_input();
				if (next_index) {
					adc.configure(analog_inputs[*next_index].config);
					analog_inputs[*next_index].pending = true;
				}
			}
		}

		/// Read the value of the currently pending input.
		/**
		 *	Returns null the pending result was not ready, otherwise returns the index of next 
		 *	input to read.
		 */
		std::optional<int> read_pending_analog_input()
		{
			int i = 0;
			while (i < analog_input_count()) {
				auto& input = analog_inputs[i];
				if (input.pending) {
					auto result = adc.read();
					if (result.config().ready == mcp3422_ready_state::result_ready) {
						input.value = result.measured_voltage() * input.coefficient;
						input.pending = false;
						break;
					} else {
						return std::nullopt;
					}
				}

				++i;
			}

			do {
				i = (i + 1) % analog_input_count();
			} while (!analog_inputs[i].active);
			return i;
		}

		gpio_scope scope;
		std::array<unipi_analog_input, 2> analog_inputs {{
			{
				0.0f,
				0,
				false,
				false,
				mcp3422_config()
			},
			{
				0.0f,
				0,
				false,
				false,
				mcp3422_config()
			},
		}};
		std::array<unipi_digital_input, 14> digital_inputs {{
			{ 4, false, false },
			{ 17, false, false },
			{ 27, false, false },
			{ 23, false, false },
			{ 22, false, false },
			{ 24, false, false },
			{ 11, false, false },
			{ 7, false, false },
			{ 8, false, false },
			{ 9, false, false },
			{ 25, false, false },
			{ 10, false, false }
		}};
		int active_analog_inputs = 0;

		mcp3422 adc = mcp3422(0x68);
		eeprom_24c02c rom = eeprom_24c02c(0x50);
	};
}
