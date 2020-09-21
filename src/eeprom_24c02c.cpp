#include "tub/hardware/eeprom_24c02c.h"

#include <stdexcept>
#include <algorithm>
#include <pigpio.h>

using namespace std;
using namespace tub::hardware;

eeprom_24c02c::eeprom_24c02c(unsigned int bus, uint_fast8_t address)
	: device(pigpio().i2c_open(bus, address))
{
}

void eeprom_24c02c::read(uint8_t address, uint8_t* buffer, uint_fast8_t count) const
{
	device.read_i2c_block_data(address, buffer, count);
}

float eeprom_24c02c::read_float(uint8_t address) const
{
	uint8_t buffer[4];
	read(address, buffer, sizeof(buffer));
	reverse(begin(buffer), end(buffer));
	return *reinterpret_cast<float*>(&buffer);
}
