#include "tub/hardware/eeprom_24c02c.h"

#include <stdexcept>
#include <algorithm>
#include <pigpio.h>

using namespace std;
using namespace tub;

eeprom_24c02c::eeprom_24c02c(unsigned int address)
{
	device = i2cOpen(1, address, 0);
}

eeprom_24c02c::~eeprom_24c02c()
{
	if (device >= 0) {
		i2cClose(device);
	}
}

void eeprom_24c02c::read(uint8_t address, uint8_t* buffer, uint_fast8_t count) const
{
	i2cReadI2CBlockData(device, address, reinterpret_cast<char*>(buffer), count);
}

float eeprom_24c02c::read_float(uint8_t address) const
{
	uint8_t buffer[4];
	read(address, buffer, sizeof(buffer));
	std::reverse(std::begin(buffer), std::end(buffer));
	return *reinterpret_cast<float*>(&buffer);
}
