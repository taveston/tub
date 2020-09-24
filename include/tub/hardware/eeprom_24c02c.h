#pragma once
#include <cstdint>
#include "tub/hardware/gpio.h"

namespace tub::hardware
{
	class eeprom_24c02c {
	public:
		eeprom_24c02c(unsigned int bus, std::uint_fast8_t address);

		void write(std::uint8_t address, const std::uint8_t* buffer, std::uint_fast8_t count);

		void read(std::uint8_t address, std::uint8_t* buffer, std::uint_fast8_t count) const;

		float read_float(std::uint8_t address) const;

	private:
		i2c_device device;
	};
}
