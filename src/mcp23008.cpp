#include "tub/hardware/mcp23008.h"
#include "tub/hardware/gpio.h"
#include <format>
#include <pigpio.h>

using namespace tub;
using namespace std;

mcp23008::mcp23008(unsigned int bus, std::uint_fast8_t address)
	: device(pigpio().i2c_open(bus, address))
{
}

mcp23008_pin mcp23008::get_gpio() const
{
	return static_cast<mcp23008_pin>(device.read_byte_data(mcp23008_register_gpio));
}

void mcp23008::set_inputs(mcp23008_pin pins)
{
	device.write_byte_data(mcp23008_register_iodir, static_cast<uint_fast8_t>(pins));
}

void mcp23008::set_outputs(mcp23008_pin pins)
{
	device.write_byte_data(mcp23008_register_iodir, static_cast<uint_fast8_t>(~pins));
}

void mcp23008::set_gpio(mcp23008_pin high_pins)
{
	device.write_byte_data(mcp23008_register_gpio, static_cast<uint_fast8_t>(high_pins));
}
