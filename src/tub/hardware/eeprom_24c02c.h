#pragma once
#include <stdexcept>
#include <pigpio.h>

namespace tub
{
	class eeprom_24c02c {
	public:
		eeprom_24c02c(unsigned int address)
		{
			device = i2cOpen(1, address, 0);
			if (device < 0) {
				std::cout << "error = " << device << std::endl;
				throw std::runtime_error("failed to open i2c device");
			}
		}

		~eeprom_24c02c()
		{
			if (device >= 0) {
				i2cClose(device);
			}
		}

		void read(std::uint8_t address, std::uint8_t* buffer, std::uint_fast8_t count)
		{
			std::cout << "handle = " << device << std::endl;
			static_assert(sizeof(std::uint8_t) == sizeof(char));
			i2cReadI2CBlockData(device, address, reinterpret_cast<char*>(buffer), count);
		}

		float read_float(std::uint8_t address)
		{
			float value;
			read(address, reinterpret_cast<std::uint8_t*>(&value), sizeof(value));
			return value;
		}

	private:
		int device;
	};
}
