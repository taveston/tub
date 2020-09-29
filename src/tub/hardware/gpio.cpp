#include "tub/hardware/gpio.h"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <mutex>

#include <pigpio.h>

using namespace tub::hardware;
using namespace std;

namespace {
	mutex init_sync;
	int pigpio_users = 0;

	string format_i2c_error(string msg, uint8_t address, int error)
	{
		ostringstream oss(move(msg));
		oss << "0x" << setfill('0') << setw(2) << hex << address;
		oss << "(" << error << ")";
		return oss.str();
	}
}

gpio_error::gpio_error(const string& what)
	: runtime_error(what)
{
}

gpio_error::gpio_error(const char* what)
	: runtime_error(what)
{
}

pigpio::pigpio()
{
	lock_guard lock(init_sync);

	if (pigpio_users == 0) {
		auto result = gpioInitialise();
		if (result < 0) {
			throw gpio_error("pigpio initialisation failed ("s + to_string(result) + ")");
		}
	}

	++pigpio_users;
}

pigpio::~pigpio()
{
	lock_guard lock(init_sync);
	if (--pigpio_users == 0) {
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
	return *this;
}

i2c_device pigpio::i2c_open(unsigned int bus, uint_fast8_t address)
{
	return i2c_device(*this, bus, address);
}

void pigpio::gpio_set_mode(unsigned int gpio, unsigned int mode)
{
	if (auto result = gpioSetMode(gpio, mode); result != 0) {
		throw gpio_error("failed to set mode on gpio "s + to_string(gpio) + "(" + to_string(mode) + ")" );
	}
}

void pigpio::gpio_set_pull_up_down(unsigned int gpio, unsigned int pud)
{
	if (auto result = gpioSetPullUpDown(gpio, pud); result != 0) {
		throw gpio_error("failed to pud on gpio "s + to_string(gpio) + "(" + to_string(pud) + ")" );
	}
}

uint_fast32_t pigpio::gpio_read_bits_0_31() const
{
	// doesn't seem to report errors
	return gpioRead_Bits_0_31();
}

i2c_device::i2c_device(pigpio gpio, unsigned int bus, uint_fast8_t address)
	: address(address), lib(gpio)
{
	auto result = i2cOpen(1, address, 0);
	if (result < 0) {
		throw gpio_error(format_i2c_error("failed to open device", address, result));
	}

	handle = static_cast<unsigned int>(result);
}

i2c_device::~i2c_device()
{
	i2cClose(handle);
}

uint8_t i2c_device::read_byte_data(uint_fast8_t reg) const
{
	auto result = i2cReadByteData(handle, reg);
	if (result < 0) {
		throw gpio_error(format_i2c_error("failed to read from device", address, result));
	}
	return static_cast<uint8_t>(result);
}

void i2c_device::write_byte_data(uint_fast8_t reg, uint_fast8_t value)
{
	auto result = i2cWriteByteData(handle, reg, value);
	if (result < 0) {
		throw gpio_error(format_i2c_error("failed to write to device", address, result));
	}
}

void i2c_device::write_byte(uint_fast8_t value)
{
	if (auto result = i2cWriteByte(handle, value); result != 0) {
		throw gpio_error(format_i2c_error("failed to write to device", address, result));
	}
}

void i2c_device::read_device(uint8_t* buffer, unsigned int count) const
{
	int result = i2cReadDevice(handle, reinterpret_cast<char*>(buffer), count);
	if (result < 0) {
		throw gpio_error(format_i2c_error("failed to read from device", address, result));
	}
}

void i2c_device::read_i2c_block_data(uint_fast8_t reg, uint8_t* buffer, unsigned int count) const
{
	auto result = i2cReadI2CBlockData(handle, reg, reinterpret_cast<char*>(buffer), count);
	if (result < 0) {
		throw gpio_error(format_i2c_error("failed to read from device", address, result));
	}
}

void i2c_device::write_i2c_block_data(uint_fast8_t reg, const uint8_t* buffer, unsigned int count) const
{
	// because prototype is not const for some reason
	char local[32] = { };
	copy_n(reinterpret_cast<const char*>(buffer), min(count, 32u), local);

	auto result = i2cWriteI2CBlockData(handle, reg, local, count);
	if (result < 0) {
		throw gpio_error(format_i2c_error("failed to write to device", address, result));
	}
}
