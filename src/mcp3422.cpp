#include "tub/hardware/mcp3422.h"
#include "tub/hardware/gpio.h"

#include <algorithm>
#include <format>
#include <pigpio.h>

using namespace tub;
using namespace std;

namespace {

	/// Gets the number of volts represented by the least significant bit of the output code.
	/**
	 *	These constants come straight from the datasheet. The value is equal to `2 × Vᵣ ÷ 2ⁿ`
	 *	where Vᵣ = 2.048 V and N = precision in bits.
	 */
	constexpr float lsb_size(mcp3422_precision precision) noexcept {
		switch (precision) {
			case mcp3422_precision::precision_18bit:
				return 15.625e-6; // 15.625 μV

			case mcp3422_precision::precision_16bit:
				return 62.5e-6; // 62.5 μV

			case mcp3422_precision::precision_14bit:
				return 250e-6; // 250 μV

			case mcp3422_precision::precision_12bit:
			default:
				return 1e-3; // 1 mV
		}
	}

	constexpr float gain_factor(mcp3422_gain gain) noexcept {
		switch (gain) {
			case mcp3422_gain::x8:
				return 8;

			case mcp3422_gain::x4:
				return 4;
			case mcp3422_gain::x2:
				return 2;

			case mcp3422_gain::x1:
			default:
				return 1;
		}
	}

	constexpr uint_fast32_t decode(const uint8_t* begin, const uint8_t* end, uint_fast32_t mask) noexcept
	{
		uint_fast32_t result = 0;
		for_each(begin, end, [&result](uint_fast32_t byte) {
			result <<= 8;
			result |= (byte & 0xff);
		});

		return (result & mask) * (begin[0] & 0x80 ? -1 : 1);
	}
}

mcp3422_config::mcp3422_config(uint_fast8_t byte) noexcept
{
	ready = static_cast<mcp3422_ready_state>(byte & mcp3422_ready_mask);
	conversion_mode = static_cast<mcp3422_conversion_mode>(byte & mcp3422_conversion_mode_mask);
	channel = static_cast<mcp3422_channel>(byte & mcp3422_channel_mask);
	precision = static_cast<mcp3422_precision>(byte & mcp3422_precision_mask);
	gain = static_cast<mcp3422_gain>(byte & mcp3422_gain_mask);
}

uint_fast8_t mcp3422_config::pack() const noexcept
{
	return (
		(static_cast<uint_fast8_t>(ready) & mcp3422_ready_mask) |
		(static_cast<uint_fast8_t>(conversion_mode) & mcp3422_conversion_mode_mask) |
		(static_cast<uint_fast8_t>(channel) & mcp3422_channel_mask) |
		(static_cast<uint_fast8_t>(precision) & mcp3422_precision_mask) |
		(static_cast<uint_fast8_t>(gain) & mcp3422_gain_mask)
	);
}

mcp3422_output::mcp3422_output() noexcept : code(0), config_byte(0)
{
}

mcp3422_output::mcp3422_output(uint8_t bytes[4]) noexcept
{
	config_byte = bytes[3];

	switch (config().precision) {
		case mcp3422_precision::precision_18bit:
			code = decode(bytes, bytes + 3, 0x01ffff);
			break;

		case mcp3422_precision::precision_16bit:
			code = decode(bytes, bytes + 2, 0xffff);
			break;

		case mcp3422_precision::precision_14bit:
			code = decode(bytes, bytes + 2, 0x3fff);
			break;

		case mcp3422_precision::precision_12bit:
			code = decode(bytes, bytes + 2, 0x0fff);
			break;
	}
}

mcp3422_config mcp3422_output::config() const noexcept
{
	return mcp3422_config(config_byte);
}

int_fast16_t mcp3422_output::raw_value() const noexcept
{
	return code;
}

float mcp3422_output::measured_voltage() const noexcept
{
	return raw_value() * lsb_size(config().precision) / gain_factor(config().gain);
}


mcp3422::mcp3422(unsigned int bus, std::uint_fast8_t address)
	: device(pigpio().i2c_open(bus, address))
{
}

void mcp3422::configure(mcp3422_config config)
{
	device.write_byte(device, config.pack());
}

mcp3422_output mcp3422::read()
{
	// the chip will output either 2 or 3 data bytes, depending on the last precision written,
	// followed by the config byte, which is repeated to fill out the buffer. Keep it simple by
	// always reading 4 bytes.
	uint8_t bytes[4] = { 0, 0, 0, 0 };
	device.read_device(bytes);
	return mcp3422_output(bytes);
}
