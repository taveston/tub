#pragma once
#include <cstdint>

namespace tub
{
	class eeprom_24c02c {
	public:
		eeprom_24c02c(unsigned int address);
		~eeprom_24c02c();

		void read(std::uint8_t address, std::uint8_t* buffer, std::uint_fast8_t count) const;
		float read_float(std::uint8_t address) const;

	private:
		int device;
	};
}
