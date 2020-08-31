#include "tub/hardware/mcp23008.h"
#include <pigpio.h>

using namespace tub;
using namespace std;

mcp23008::mcp23008(int address)
{
	device = i2cOpen(1, address, 0);
}

mcp23008::~mcp23008()
{
	i2cClose(device);
}

mcp23008_pin mcp23008::get_gpio() const
{
	return static_cast<mcp23008_pin>(i2cReadByteData(device, mcp23008_register_gpio));
}

void mcp23008::set_inputs(mcp23008_pin pins)
{
	i2cWriteByteData(device, mcp23008_register_iodir, static_cast<uint_fast8_t>(pins));
}

void mcp23008::set_outputs(mcp23008_pin pins)
{
	i2cWriteByteData(device, mcp23008_register_iodir, static_cast<uint_fast8_t>(~pins));
}

void mcp23008::set_gpio(mcp23008_pin high_pins)
{
	i2cWriteByteData(device, mcp23008_register_gpio, static_cast<uint_fast8_t>(high_pins));
}
