#pragma once
#include <pigpio.h>

namespace tub
{
	std::uint_fast8_t mcp23008_register_iodir = 0x00;
	std::uint_fast8_t mcp23008_register_ipol = 0x01;
	std::uint_fast8_t mcp23008_register_gpinten = 0x02;
	std::uint_fast8_t mcp23008_register_defval = 0x03;
	std::uint_fast8_t mcp23008_register_intcon = 0x04;
	std::uint_fast8_t mcp23008_register_iocon = 0x05;
	std::uint_fast8_t mcp23008_register_gppu = 0x06;
	std::uint_fast8_t mcp23008_register_intf = 0x07;
	std::uint_fast8_t mcp23008_register_intcap = 0x08;
	std::uint_fast8_t mcp23008_register_gpio = 0x09;
	std::uint_fast8_t mcp23008_register_olat = 0x0a;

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
		mcp23008(int address)
		{
			device = i2cOpen(1, address, 0);
		}

		~mcp23008()
		{
			i2cClose(device);
		}

		void set_inputs(mcp23008_pin pins)
		{
			i2cWriteByteData(device, mcp23008_register_iodir, static_cast<std::uint_fast8_t>(pins));
		}

		void set_outputs(mcp23008_pin pins)
		{
			i2cWriteByteData(device, mcp23008_register_iodir, static_cast<std::uint_fast8_t>(~pins));
		}

		mcp23008_pin get_gpio()
		{
			return static_cast<mcp23008_pin>(i2cReadByteData(device, mcp23008_register_gpio));
		}

		void set_gpio(mcp23008_pin high_pins)
		{
			i2cWriteByteData(device, mcp23008_register_gpio, static_cast<std::uint_fast8_t>(high_pins));
		}
 
	private:
		unsigned int device;
	};
}
