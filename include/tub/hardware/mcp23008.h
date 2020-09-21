#pragma once
#include <cstdint>
#include "tub/hardware/gpio.h"

namespace tub::hardware
{
	constexpr std::uint_fast8_t mcp23008_register_iodir = 0x00;
	constexpr std::uint_fast8_t mcp23008_register_ipol = 0x01;
	constexpr std::uint_fast8_t mcp23008_register_gpinten = 0x02;
	constexpr std::uint_fast8_t mcp23008_register_defval = 0x03;
	constexpr std::uint_fast8_t mcp23008_register_intcon = 0x04;
	constexpr std::uint_fast8_t mcp23008_register_iocon = 0x05;
	constexpr std::uint_fast8_t mcp23008_register_gppu = 0x06;
	constexpr std::uint_fast8_t mcp23008_register_intf = 0x07;
	constexpr std::uint_fast8_t mcp23008_register_intcap = 0x08;
	constexpr std::uint_fast8_t mcp23008_register_gpio = 0x09;
	constexpr std::uint_fast8_t mcp23008_register_olat = 0x0a;

	enum class mcp23008_pin : std::uint_fast8_t {
		none = 0x00,
		pin0 = 0x01,
		pin1 = 0x02,
		pin2 = 0x04,
		pin3 = 0x08,
		pin4 = 0x10,
		pin5 = 0x20,
		pin6 = 0x40,
		pin7 = 0x80,
		all = 0xff
	};

	inline mcp23008_pin operator|(mcp23008_pin a, mcp23008_pin b)
	{
		return static_cast<mcp23008_pin>(static_cast<std::uint_fast8_t>(a) | static_cast<std::uint_fast8_t>(b));
	}

	inline mcp23008_pin operator&(mcp23008_pin a, mcp23008_pin b)
	{
		return static_cast<mcp23008_pin>(static_cast<std::uint_fast8_t>(a) & static_cast<std::uint_fast8_t>(b));
	}

	inline mcp23008_pin operator~(mcp23008_pin value)
	{
		return static_cast<mcp23008_pin>(~static_cast<std::uint_fast8_t>(value));
	}

	inline mcp23008_pin& operator|=(mcp23008_pin& a, mcp23008_pin b)
	{
		return a = a | b;
	}

	inline mcp23008_pin& operator&=(mcp23008_pin& a, mcp23008_pin b)
	{
		return a = a & b;
	}

	class mcp23008 {
	public:
		mcp23008(unsigned int bus, std::uint_fast8_t address);

		mcp23008_pin get_gpio() const;

		void set_inputs(mcp23008_pin pins);
		void set_outputs(mcp23008_pin pins);
		void set_gpio(mcp23008_pin high_pins);

	private:
		i2c_device device;
	};
}
