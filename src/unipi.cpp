#include "tub/hardware/unipi.h"
#include <pigpio.h>

using namespace tub;
using namespace std;

namespace {
	constexpr mcp23008_pin select_output_pin(int digital_output) {
		switch(digital_output) {
			case 0: return mcp23008_pin::pin7;
			case 1: return mcp23008_pin::pin6;
			case 2: return mcp23008_pin::pin5;
			case 3: return mcp23008_pin::pin4;
			case 4: return mcp23008_pin::pin3;
			case 5: return mcp23008_pin::pin2;
			case 6: return mcp23008_pin::pin1;
			case 7: return mcp23008_pin::pin0;
			default: return mcp23008_pin::none;
		}
	}
}

unipi::unipi()
{
	analog_inputs[0].coefficient = rom.read_float(0xf0);
	analog_inputs[1].coefficient = rom.read_float(0xf4);
	digital_inputs[0].gpio = 4;
	digital_inputs[1].gpio = 17;
	digital_inputs[2].gpio = 27;
	digital_inputs[3].gpio = 23;
	digital_inputs[4].gpio = 22;
	digital_inputs[5].gpio = 24;
	digital_inputs[6].gpio = 11;
	digital_inputs[7].gpio = 7;
	digital_inputs[8].gpio = 8;
	digital_inputs[9].gpio = 9;
	digital_inputs[10].gpio = 25;
	digital_inputs[11].gpio = 10;

	// NOTE: these inputs are connected through the P5 header which is not available on rpi b+ onwards
	digital_inputs[12].gpio = 31;
	digital_inputs[13].gpio = 30;

	relays.set_outputs(mcp23008_pin::all);
	active_outputs = relays.get_gpio();
}

void unipi::configure_digital_input(int index, bool active)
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

void unipi::configure_analog_input(
		int index,
		bool enabled,
		mcp3422_precision precision,
		mcp3422_gain gain)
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

bool unipi::digital_input(int index) const
{
	return index >= 0 && index < digital_input_count() && digital_inputs[index].value;
}

float unipi::analog_input(int index) const
{
	if (index >= 0 && index < analog_input_count()) {
		return analog_inputs[index].value;
	} else {
		return 0.0f;
	}
}

int unipi::digital_input_count() const
{
	return static_cast<int>(digital_inputs.size());
}

int unipi::analog_input_count() const
{
	return static_cast<int>(analog_inputs.size());
}

bool unipi::digital_output(int index)
{
	return (active_outputs & select_output_pin(index)) != mcp23008_pin::none;
}

void unipi::set_digital_output(int index, bool value)
{
	if (index == unipi_all) {
		for (int i = 0; i < 8; ++i) {
			set_digital_output(i, value);
		}
	} else if (value) {
		active_outputs |= select_output_pin(index);
	} else {
		active_outputs &= ~select_output_pin(index);
	}
}

void unipi::sync()
{
	sync_digital_inputs();
	sync_analog_inputs();
	sync_digital_outputs();
}

void unipi::sync_digital_inputs()
{
	uint32_t bits = gpioRead_Bits_0_31();

	for (auto& input : digital_inputs) {
		if (input.active) {
			input.value = (bits & (1 << input.gpio)) == 0;
		}
	}
}

void unipi::sync_analog_inputs()
{
	if (active_analog_inputs > 0) {
		auto next_index = read_pending_analog_input();
		if (next_index) {
			auto& input = analog_inputs[*next_index];
			adc.configure(input.config);
			input.pending = true;
		}
	}
}

void unipi::sync_digital_outputs()
{
	relays.set_gpio(active_outputs);
}

/// Read the value of the currently pending input.
/**
 *	Returns null the pending result was not ready, otherwise returns the index of next 
 *	input to read.
 */
optional<int> unipi::read_pending_analog_input()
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
				return nullopt;
			}
		}

		++i;
	}

	do i = (i + 1) % analog_input_count();
	while (!analog_inputs[i].active);

	return i;
}
