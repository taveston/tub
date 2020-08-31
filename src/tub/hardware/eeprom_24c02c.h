#pragma once
#include <stdexcept>
#include <algorithm>
#include <pigpio.h>

namespace tub
{
	class eeprom_24c02c {
	public:
		eeprom_24c02c(unsigned int address)
		{
			device = i2cOpen(1, address, 0);
		}

		~eeprom_24c02c()
		{
			if (device >= 0) {
				i2cClose(device);
			}
		}

		void read(std::uint8_t address, std::uint8_t* buffer, std::uint_fast8_t count)
		{
			i2cReadI2CBlockData(device, address, reinterpret_cast<char*>(buffer), count);
		}

		float read_float(std::uint8_t address)
		{
			std::uint8_t buffer[4];
			read(address, buffer, sizeof(buffer));
			std::reverse(std::begin(buffer), std::end(buffer));
			return *reinterpret_cast<float*>(&buffer);
		}

	private:
		int device;
	};
}
