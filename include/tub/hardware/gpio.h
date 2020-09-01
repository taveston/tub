#pragma once
#include <cstdint>
#include <cstddef>
#include <stdexcept>

namespace tub
{
	class gpio_error : std::runtime_error {
	public:
		gpio_error(const std::string& what);
		gpio_error(const char* what);
	};

	class i2c_device {
	public:
		~i2c_device();

		i2c_device(const i2c_device&) = delete;
		i2c_device& operator=(const i2c_device&) = delete;

		i2c_device(i2c_device&&) = default;
		i2c_device& operator=(i2c_device&&) = default;

		std::uint8_t read_byte_data(std::uint_fast8_t reg);

		void read_device(std::uint8_t* buffer, unsigned int count);

		template <unsigned int Size>
		void read_device(std::uint8_t (&buffer)[Size])
		{
			read_device(buffer, Size);
		}

		void write_byte_data(std::uint_fast8_t reg, std::uint_fast8_t value);

		void write_byte(std::uint_fast8_t value);

		void read_i2c_block_data(std::uint_fast8_t reg, std::uint8_t* buffer, unsigned int count);

		template <unsigned int Size>
		void read_i2c_block_data(std::uint_fast8_t reg, std::uint8_t (&buffer)[Size])
		{
			read_i2c_block_data(reg, buffer, Size);
		}

	private:
		friend class tub::pigpio;
		i2c_device(pigpio gpio, unsigned int bus, std::uint_fast8_t address);

		unsigned int handle;
		std::uint8_t address;
		[[no_unique_address]] pigpio lib;
	};

	class pigpio {
	public:
		pigpio();
		~pigpio();

		pigpio(const gpio&);
		pigpio(gpio&&);
		pigpio& operator=(const gpio&);
		pigpio& operator=(gpio&&);

		i2c_device i2c_open(unsigned int bus, std::uint_fast8_t address);

		i2c_device i2c_open(unsigned int bus, std::uint_fast8_t address) &&;

		void gpio_set_mode(unsigned int pgio, unsigned int mode);

		void gpio_set_pull_up_down(unsigned int pgio, unsigned int mode);

		std::uint_fast32_t gpio_read_bits_0_31();
	};
}
