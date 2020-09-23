#pragma once
#include <cstdint>
#include <cstddef>
#include <stdexcept>

namespace tub::hardware
{
	class gpio_error : public std::runtime_error {
	public:
		gpio_error(const std::string& what);
		gpio_error(const char* what);
	};

	class i2c_device;

	class pigpio {
	public:
		pigpio();
		~pigpio();

		pigpio(const pigpio&);
		pigpio(pigpio&&);
		pigpio& operator=(const pigpio&);
		pigpio& operator=(pigpio&&);

		i2c_device i2c_open(unsigned int bus, std::uint_fast8_t address);

		void gpio_set_mode(unsigned int pgio, unsigned int mode);

		void gpio_set_pull_up_down(unsigned int pgio, unsigned int mode);

		std::uint_fast32_t gpio_read_bits_0_31() const;
	};

	class i2c_device {
	public:
		~i2c_device();

		i2c_device(const i2c_device&) = delete;
		i2c_device& operator=(const i2c_device&) = delete;

		i2c_device(i2c_device&&) = default;
		i2c_device& operator=(i2c_device&&) = default;

		std::uint8_t read_byte_data(std::uint_fast8_t reg) const;

		void read_device(std::uint8_t* buffer, unsigned int count) const;

		template <unsigned int Size>
		void read_device(std::uint8_t (&buffer)[Size]) const
		{
			read_device(buffer, Size);
		}

		void write_byte_data(std::uint_fast8_t reg, std::uint_fast8_t value);

		void write_byte(std::uint_fast8_t value);

		void read_i2c_block_data(std::uint_fast8_t reg, std::uint8_t* buffer, unsigned int count) const;

		void write_i2c_block_data(std::uint_fast8_t reg, const std::uint8_t* buffer, unsigned int count) const;

		template <unsigned int Size>
		void read_i2c_block_data(std::uint_fast8_t reg, std::uint8_t (&buffer)[Size]) const
		{
			read_i2c_block_data(reg, buffer, Size);
		}

	private:
		friend pigpio;
		i2c_device(pigpio gpio, unsigned int bus, std::uint_fast8_t address);

		unsigned int handle;
		std::uint8_t address;
		[[no_unique_address]] pigpio lib;
	};
}
