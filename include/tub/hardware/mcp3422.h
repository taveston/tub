#pragma once
#include <cstdint>
#include "tub/hardware/gpio.h"

namespace tub::hardware {
	constexpr std::uint_fast8_t mcp3422_ready_mask = 0x80;
	constexpr std::uint_fast8_t mcp3422_channel_mask = 0x60;
	constexpr std::uint_fast8_t mcp3422_conversion_mode_mask = 0x10;
	constexpr std::uint_fast8_t mcp3422_precision_mask = 0x0c;
	constexpr std::uint_fast8_t mcp3422_gain_mask = 0x03;

	enum class mcp3422_ready_state : std::uint_fast8_t {
		result_ready = 0x00,
		no_update = 0x80,
		initiate_conversion = 0x80,
		none = 0x00
	};

	enum class mcp3422_conversion_mode : std::uint_fast8_t {
		continuous = 0x10,
		one_shot = 0x00
	};

	enum class mcp3422_channel : std::uint_fast8_t {
		channel_1 = 0x00,
		channel_2 = 0x20,
	};

	enum class mcp3422_precision : std::uint_fast8_t  {
		precision_12bit = 0x00,
		precision_14bit = 0x04,
		precision_16bit = 0x08,
		precision_18bit = 0x0c
	};

	enum class mcp3422_gain : std::uint_fast8_t {
		x1 = 0x00,
		x2 = 0x01,
		x4 = 0x02,
		x8 = 0x03
	};

	struct mcp3422_config {
		mcp3422_ready_state ready;
		mcp3422_conversion_mode conversion_mode;
		mcp3422_channel channel = mcp3422_channel::channel_1;
		mcp3422_precision precision;
		mcp3422_gain gain = mcp3422_gain::x1;

		mcp3422_config(std::uint_fast8_t byte = 0) noexcept;
		std::uint_fast8_t pack() const noexcept;
	};

	class mcp3422_output {
	public:
		mcp3422_output() noexcept;
		mcp3422_output(std::uint8_t bytes[4]) noexcept;

		mcp3422_config config() const noexcept;
		std::int_fast16_t raw_value() const noexcept;
		float measured_voltage() const noexcept;

	private:
		std::int_fast32_t code;
		std::uint_fast8_t config_byte;
	};

	class mcp3422 {
	public:
		mcp3422(unsigned int bus, std::uint_fast8_t address);

		void configure(mcp3422_config config);
		mcp3422_output read();

	private:
		i2c_device device;
	};
}
