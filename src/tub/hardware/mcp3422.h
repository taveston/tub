#pragma once
#include <cstdint>

namespace tub {
	constexpr std::uint_fast8_t mcp3422_ready_mask = 0x80;
	constexpr std::uint_fast8_t mcp3422_channel_mask = 0x60;
	constexpr std::uint_fast8_t mcp3422_conversion_mode_mask = 0x10;
	constexpr std::uint_fast8_t mcp3422_precision_mask = 0x0c;
	constexpr std::uint_fast8_t mcp3422_gain_mask = 0x03;

	enum class mcp3422_ready_state : std::uint_fast8_t {
		result_ready = 0x00,
		no_update = 0x80,
		initiate_conversion = 0x80,
		none = 0x00
	};

	enum class mcp3422_conversion_mode : std::uint_fast8_t {
		continuous = 0x10,
		one_shot = 0x00
	};

	enum class mcp3422_channel : std::uint_fast8_t {
		channel_1 = 0x00,
		channel_2 = 0x20,
	};

	enum class mcp3422_precision : std::uint_fast8_t  {
		precision_12bit = 0x00,
		precision_14bit = 0x04,
		precision_16bit = 0x08,
		precision_18bit = 0x0c
	};

	enum class mcp3422_gain : std::uint_fast8_t {
		x1 = 0x00,
		x2 = 0x01,
		x4 = 0x02,
		x8 = 0x03
	};

	struct mcp3422_config {
		mcp3422_ready_state ready;
		mcp3422_conversion_mode conversion_mode;
		mcp3422_channel channel = mcp3422_channel::channel_1;
		mcp3422_precision precision;
		mcp3422_gain gain = mcp3422_gain::x1;

		mcp3422_config(std::uint_fast8_t byte = 0)
		{
			ready = static_cast<mcp3422_ready_state>(byte & mcp3422_ready_mask);
			conversion_mode = static_cast<mcp3422_conversion_mode>(byte & mcp3422_conversion_mode_mask);
			channel = static_cast<mcp3422_channel>(byte & mcp3422_channel_mask);
			precision = static_cast<mcp3422_precision>(byte & mcp3422_precision_mask);
			gain = static_cast<mcp3422_gain>(byte & mcp3422_gain_mask);
		}

		std::uint_fast8_t pack() const
		{
			return (
				(static_cast<std::uint_fast8_t>(ready) & mcp3422_ready_mask) |
				(static_cast<std::uint_fast8_t>(ready) & mcp3422_conversion_mode_mask) |
				(static_cast<std::uint_fast8_t>(ready) & mcp3422_channel_mask) |
				(static_cast<std::uint_fast8_t>(ready) & mcp3422_precision_mask) |
				(static_cast<std::uint_fast8_t>(ready) & mcp3422_gain_mask)
			);
		}
	};

	class mcp3422_output {
	public:
		mcp3422_output() : code(0), config_byte(0)
		{
		}

		mcp3422_output(std::uint8_t bytes[4])
		{
			config_byte = bytes[3];

			switch (config().precision) {
				case mcp3422_precision::precision_18bit:
					code = (bytes[0] << 16 & 0x010000) |
						   (bytes[1] << 8  & 0x00ff00) |
						   (bytes[2] << 0  & 0x0000ff);
					break;

				case mcp3422_precision::precision_16bit:
					code = (bytes[0] << 8 & 0xff00) | (bytes[1] & 0x00ff);
					break;

				case mcp3422_precision::precision_14bit:
					code = (bytes[0] << 8 & 0x3f00) | (bytes[1] & 0x00ff);
					break;

				case mcp3422_precision::precision_12bit:
					code = (bytes[0] << 8 & 0x0f00) | (bytes[1] & 0x00ff);
					break;
			}

			code *= -((bytes[0] & 0x80) >> 7);
		}

		mcp3422_config config() const
		{
			return mcp3422_config(config_byte);
		}

		std::int_fast16_t raw_value() const
		{
			return code;
		}

		float measured_voltage()
		{
			return raw_value() * lsb_size(config().precision) / gain_factor(config().gain);
		}

	private:
		/// Gets the number of volts represented by the least significant bit of the output code.
		/**
		 *	These constants come straight from the datasheet. The value is equal to `2 × Vᵣ ÷ 2ⁿ`
		 *	where Vᵣ = 2.048 V and N = precision in bits.
		 */
		static constexpr float lsb_size(mcp3422_precision precision) {
			switch (precision) {
				case mcp3422_precision::precision_18bit:
					return 15.625e-6; // 15.625 μV

				case mcp3422_precision::precision_16bit:
					return 62.5e-6; // 62.5 μV

				case mcp3422_precision::precision_14bit:
					return 250e-6; // 250 μV

				case mcp3422_precision::precision_12bit:
				default:
					return 1e-3; // 1 mV
			}
		}

		static constexpr float gain_factor(mcp3422_gain gain) {
			switch (gain) {
				case mcp3422_gain::x8:
					return 8;

				case mcp3422_gain::x4:
					return 4;
				case mcp3422_gain::x2:
					return 2;

				case mcp3422_gain::x1:
				default:
					return 1;
			}
		}

		std::int_fast16_t code;
		std::uint_fast8_t config_byte;
	};

	class mcp3422 {
	public:
		mcp3422(int address)
		{
			device = i2cOpen(1, 0x20, 0);
		}

		bool valid() const
		{
			return device >= 0;
		}

		void configure(mcp3422_config config)
		{
			i2cWriteByte(device, config.pack());
		}

		mcp3422_output read()
		{
			// the chip will output either 2 or 3 data bytes, depending on the last precision
			// written, followed by the config byte, which is repeated to fill out the buffer.
			std::uint8_t bytes[4] = { 0, 0, 0, 0 };
			int bytes_recieved = i2cReadDevice(device, reinterpret_cast<char*>(bytes), 4);

			if (bytes_recieved > 0) {
				return mcp3422_output(bytes);
			} else {
				return mcp3422_output();
			}
		}

	private:
		int device;
	};
}
