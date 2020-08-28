#pragma once
#include <array>
#include <pigpio.h>
#include "mcp3422.h"
#include "gpio_scope.h"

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

	constexpr int unipi_all_inputs = -1;

	class unipi {
	public:
		unipi()
		{
			digital_inputs = {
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
			};

			// MCP3422 ADC at address 0x68.
			constexpr unsigned flow_sensor_gpio = 4;

			gpioSetMode(flow_sensor_gpio, PI_INPUT);
			gpioSetPullUpDown(flow_sensor_gpio, PI_PUD_UP);
		}

		void configure_digital_input(int index, bool active)
		{
			if (index == unipi_all_inputs) {
				for (int i = 0; i < static_cast<int>(digital_inputs.size()); ++i) {
					configure_digital_input(i, active);
				}
			} else {
				auto& input = inputs[index];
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
			auto config = mcp3422_config();
			switch (input) {
				case unipi_analog_input::ai_1:
					config.channel = mcp3422_channel::channel_1;
					break;

				case unipi_analog_input::ai_2:
					config.channel = mcp3422_channel::channel_2;
					break;
			}

			config.precision = precision;
			config.gain = gain;
			config.ready_state = mcp3422_ready_state::initiate_conversion;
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

		bool digital_input(int index)
		{
			return digital_inputs[index].value;
		}

		float analog_input(int index)
		{
			return analog_inputs[index].value;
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
					input.value = bits & (1 << input.gpio);
				}
			}
		}

		void sync_analog_inputs()
		{
			if (active_analog_inputs > 0) {
				auto index = read_next_pending_input();
				if (index) {
					// advance to next active input (the same if only one is active)
					auto next_index = (*index + 1) % analog_inputs.size();
					while (!analog_inputs[next_index].active) {
						next_index = (next_index + 1) % analog_inputs.size();
					}

					adc.write(analog_inputs[next_index].config);
					analog_inputs[next_index].pending = true;
				}
			}
		}

		/// Read the value of any pending inputs.
		/**
		 *	Returns null if no inputs were ready, otherwise returns the index of the input that was
		 *	read.
		 */
		std::optional<std::size_t> read_next_pending_input()
		{
			for (std::size_t i = 0; i < analog_inputs.size(); ++i) {
				if (input.pending) {
					auto result = adc.read();
					if (result.config().ready_state == mcp3422_ready_state::result_ready) {
						input.last_value = result.voltage() * input.coefficient;
						input.pending = false;
						return i;
					} else {
						return std::nullopt_t;
					}
				}
			}
		}

		gpio_scope scope;
		std::array<unipi_analog_input, 2> analog_inputs;
		std::array<unipi_digital_input, 14> digital_inputs;
		int active_analog_inputs = 0;
		mcp3422 adc(0x68);
	};
}
