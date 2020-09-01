#include "tub/hardware/gpio.h"

#include <mutex>
#include <format>
#include <pigpio.h>

using namespace tub;
using namespace std;

namespace {
	std::mutex init_sync;
	int pigpio_users = 0;
}

gpio_error::gpio_error(const string& what)
	: runtime_error(what)
{
}

gpio_error(const char* what)
	: runtime_error(what)
{
}

pigpio::pigpio()
{
	lock_guard lock(init_sync);

	if (gpio_users == 0) {
		auto result = gpioInitialise();
		if (result < 0) {
			throw gpio_error(std::format("pigpio initialisation failed ({})", result));
		}
	}

	++pigpio_users;
}

pigpio::~pigpio()
{
	lock_guard lock(init_sync);
	if (--gpio_users == 0) {
		gpioTerminate();
	}
}

pigpio::pigpio(pigpio&&) = default;
pigpio& pigpio::operator=(pigpio&&) = default;

pigpio::pigpio(const pigpio&)
{
	lock_guard lock(init_sync);
	++pigpio_users;
}

pigpio& pigpio::operator=(const pigpio&)
{
	lock_guard lock(init_sync);
	++pigpio_users;
}

i2c_device pigpio::i2c_open(unsigned int bus, std::uint_fast8_t address)
{
	return i2c_device(*this, bus, address);
}

i2c_device pigpio::i2c_open(unsigned int bus, std::uint_fast8_t address) &&
{
	return i2c_device(*this, bus, address);
}

void pigpio::gpio_set_mode(unsigned int gpio, unsigned int mode)
{
	if (auto result = gpioSetMode(gpio, mode); result != 0) {
		throw gpio_error(format("failed to set mode gpio {} ({})", gpio, result);
	}
}

void pigpio::gpio_set_pull_up_down(unsigned int gpio, unsigned int pud)
{
	if (auto result = gpioSetPullUpDown(gpio, pud); result != 0) {
		throw gpio_error(format("failed to pud on gpio {} ({})", gpio, result);
	}
}

std::uint_fast32_t gpio_read_bits_0_31()
{
	// doesn't seem to report errors
	return gpioRead_Bits_0_31();
}

i2c_device::i2c_device(pigpio gpio, unsigned int bus, std::uint_fast8_t address)
	: lib(gpio), address(address)
{
	auto result = i2cOpen(1, address, 0);
	if (result < 0) {
		throw gpio_error(format("device {:#02} not available: ({})", address, result);
	}

	handle = static_cast<unsigned int>(result);
}

i2c_device::~i2c_device()
{
	i2cClose(handle);
}

std::uint8_t i2c_device::read_byte_data(std::uint_fast8_t reg)
{
	auto result = i2cReadByteData(handle, reg, value);
	if (result < 0) {
		throw gpio_error(format("failed to read from device {:#02} ({})", address, result));
	}
}

void i2c_device::write_byte_data(std::uint_fast8_t reg, std::uint_fast8_t value)
{
	auto result = i2cWriteByteData(device, reg, value);
	if (result < 0) {
		throw gpio_error(format("failed to reite to device {:#02} ({})", address, result));
	}
}

void i2c_device::write_byte(std::uint_fast8_t value)
{
	if (auto result = i2cWriteByte(handle, value); result != 0) {
		throw gpio_error(format("failed to write to device {:#02} ({})", address, result);
	}
}

void i2c_device::read_device(i2c_handle handle, std::byte* buffer, unsigned int count)
{
	int result = i2cReadDevice(handle, reinterpret_cast<char*>(buffer), count);
	if (result < 0) {
		throw gpio_error(format("failed to read from device {:#02} ({})", address, result));
	}
}

void i2c_device::read_i2c_block_data(std::uint_fast8_t reg, std::uint8_t* buffer, unsigned int count)
{
	auto result = i2cReadI2CBlockData(handle, reg, reinterpret_cast<char*>(buffer), count);
	if (result < 0) {
		throw gpio_error(format("failed to read from device {:#02} ({})", address, result));
	}
}
