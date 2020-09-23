#include "tub/hardware/unipi.h"
#include <optional>
#include <pigpio.h>

using namespace tub::hardware;
using namespace std;

namespace {
	// Map a relay index to the correct pin on the IO expander chip.
	constexpr mcp23008_pin select_relay_pin(int relay) {
		switch(relay) {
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
	analogue_inputs[0].coefficient = rom.read_float(0xf0);
	analogue_inputs[1].coefficient = rom.read_float(0xf4);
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
	// digital_inputs[12].gpio = 31;
	// digital_inputs[13].gpio = 30;

	// configure all relay pins as outputs and fetch initial state
	relays.set_outputs(mcp23008_pin::all);
	active_outputs = relays.get_gpio();
}

void unipi::write_eeprom(uint_fast8_t offset, const std::byte* buffer_start, uint_fast8_t length)
{
	const uint_fast8_t max_address = 0xe0;

	if (uint_fast16_t{offset} + length > max_address) {
		throw logic_error("attempt to overwrite reserved eeprom address");
	}

	rom.write(offset, buffer_start, length);
}

void unipi::read_eeprom(std::uint8_t offset, std::byte* buffer_start, std::uint8_t length)
{
	rom.read(offset, buffer_start, length);
}

int unipi::digital_input_count() const noexcept
{
	return static_cast<int>(digital_inputs.size());
}

int unipi::analogue_input_count() const noexcept
{
	return static_cast<int>(analogue_inputs.size());
}

int unipi::relay_count() const noexcept
{
	return 8;
}

bool unipi::digital_input(int index) const noexcept
{
	return index >= 0 && index < digital_input_count() && digital_inputs[index].value;
}

float unipi::analogue_input(int index) const noexcept
{
	if (index >= 0 && index < analogue_input_count()) {
		return analogue_inputs[index].value;
	} else {
		return 0.0f;
	}
}

bool unipi::relay_state(int index) const noexcept
{
	return (active_outputs & select_relay_pin(index)) != mcp23008_pin::none;
}

void unipi::activate_relay(int index, bool value) noexcept
{
	if (index == unipi_all) {
		for (int i = 0; i < 8; ++i) {
			activate_relay(i, value);
		}
	} else if (value) {
		active_outputs |= select_relay_pin(index);
	} else {
		active_outputs &= ~select_relay_pin(index);
	}
}

void unipi::configure_digital_input(int index, bool enabled) noexcept
{
	if (index == unipi_all) {
		for (int i = 0; i < digital_input_count(); ++i) {
			configure_digital_input(i, enabled);
		}
	} else if (index >= 0 && index < digital_input_count()) {
		auto& input = digital_inputs[index];
		input.active = enabled;
		input.value = false;
		input.configured = false;
	}
}

void unipi::configure_analogue_input(
		int index,
		bool enabled,
		mcp3422_precision precision,
		mcp3422_gain gain) noexcept
{
	if (index == unipi_all) {
		for (int i = 0; i < analogue_input_count(); ++i) {
			configure_analogue_input(i, enabled);
		}
	} else if (index >= 0 && index < analogue_input_count()) {
		auto config = mcp3422_config();

		config.channel = index == 1 ? mcp3422_channel::channel_2 : mcp3422_channel::channel_1;
		config.precision = precision;
		config.gain = gain;
		config.ready = mcp3422_ready_state::initiate_conversion;
		config.conversion_mode = mcp3422_conversion_mode::one_shot;

		auto& input = analogue_inputs[index];
		if (!input.active && enabled) {
			++active_analogue_inputs;
		} else if (input.active && !enabled) {
			--active_analogue_inputs;
		}

		input.active = enabled;
		input.pending = false;
		input.config = config;
		input.value = 0.0f;
	}
}

void unipi::sync()
{
    sync_inputs();
    sync_outputs();
}

void unipi::sync_inputs()
{
    sync_digital_inputs();
    sync_analogue_inputs();
}

void unipi::sync_outputs()
{
    sync_relays();
}

void unipi::sync_digital_inputs()
{
	for (auto& input : digital_inputs) {
		if (input.active && !input.configured) {
			gpio.gpio_set_mode(input.gpio, PI_INPUT);
			gpio.gpio_set_pull_up_down(input.gpio, PI_PUD_UP);
		}
	}

	uint32_t bits = gpio.gpio_read_bits_0_31();
	for (auto& input : digital_inputs) {
		if (input.active) {
			input.value = (bits & (1 << input.gpio)) == 0;
		}
	}
}

void unipi::sync_analogue_inputs()
{
	auto next_index = read_pending_analogue_input();
	if (next_index) {
		auto& input = analogue_inputs[*next_index];
		adc.configure(input.config);
		input.pending = true;
	}
}

void unipi::sync_relays()
{
	relays.set_gpio(active_outputs);
}

/**
 *  Read the value of the currently pending input and returns the index of next input to read, or
 *  null if the pending result was not ready or no inputs are active.
 */
optional<int> unipi::read_pending_analogue_input()
{
	if (active_analogue_inputs <= 0) {
		return nullopt;
	}

	int i = 0;
	while (i < analogue_input_count()) {
		auto& input = analogue_inputs[i];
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

	do { i = (i + 1) % analogue_input_count(); }
	while (!analogue_inputs[i].active);

	return i;
}
