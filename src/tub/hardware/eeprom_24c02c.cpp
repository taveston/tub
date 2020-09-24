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
	int_fast16_t remaining = count;
	while (remaining > 0) {
		device.read_i2c_block_data(address, buffer, min<uint_fast8_t>(static_cast<uint_fast8_t>(remaining), 32));
		remaining -= 32;
		buffer += 32;
		address += 32;
	}
}

void eeprom_24c02c::write(uint8_t address, const uint8_t* buffer, uint_fast8_t count)
{
	int_fast16_t remaining = count;
	while (remaining > 0) {
		device.write_i2c_block_data(address, buffer, min<uint_fast8_t>(static_cast<uint_fast8_t>(remaining), 32));
		remaining -= 32;
		buffer += 32;
		address += 32;
	}
}

float eeprom_24c02c::read_float(uint8_t address) const
{
	uint8_t buffer[4];
	read(address, buffer, sizeof(buffer));
	reverse(begin(buffer), end(buffer));
	return *reinterpret_cast<float*>(&buffer);
}
