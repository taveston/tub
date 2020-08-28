#include <pigpio.h>

#include <chrono>

namespace tub {
}

namespace tub {
	struct gpio_scope
	{
		gpio_scope() {
			gpioInitialise();
		}

		~gpio_scope() {
			gpioTerminate();
		}
	}

	enum class circulation_mode {
		none = 0,
		slow,
		fast
	};

	enum class heat_mode {
		standby = 0,
		ready
	};

	using tub_clock = chrono::steady_clock;

	struct controller_settings {
		circulation_mode circulation_mode;
		heat_mode heat_mode;
		tub_clock::duration timeout;
		float standby_setpoint;
		float ready_setpoint;
		bool jets_on;
		bool lights_on;
	};

	enum class mcp23008_register : unsigned {
		iodir = 0x00,
		gpio = 0x09
	};

	class tub_relays {
	public:
		tub_relays() {
			device = i2cOpen(1, 0x20, 0);

			if (device < 0) {
				std::terminate();
			}

			// set all pins as outputs
			i2cWriteByteData(device, mcp23008_register::iodir, 0x00);
		}

		~tub_relays() {
			if (device >= 0) {
				i2cClose(device);
			}
		}

		void heater(bool value)
		{
			flags.set(7, value);
		}

		void circulation_pump(bool value)
		{
			flags.set(6, value);
		}

		void high_speed(bool value)
		{
			flags.set(5, value);
		}

		void jets(bool value)
		{
			flags.set(4, value);
		}

		void lights(bool value)
		{
			flags.set(3, value);
		}

		void flush()
		{
			if (device >= 0) {
				i2cWriteByteData(device, mcp23008_register::gpio, flags.toulong());
			}
		}

	private:
		int device;
		std::bitset<8> flags;
	};

	constexpr MCP3422_CONFIG_RDY = 0x80;
	constexpr MCP3422_CONFIG_CHANNEL_1 = 0x00;
	constexpr MCP3422_CONFIG_CHANNEL_2 = 0x20;
	constexpr MCP3422_CONFIG_CONTINUOUS = 0x10;
	constexpr MCP3422_CONFIG_SAMPLE_RATE_240 = 0x00; // 240 SPS / 12 bits
	constexpr MCP3422_CONFIG_SAMPLE_RATE_60 = 0x04; // 60 SPS / 14 bits
	constexpr MCP3422_CONFIG_SAMPLE_RATE_15 = 0x08; // 15 SPS / 16 bits
	constexpr MCP3422_CONFIG_SAMPLE_RATE_4 = 0x0C; // 3.75 SPS / 18 bits
	constexpr MCP3422_CONFIG_GAIN_X1 = 0x00;
	constexpr MCP3422_CONFIG_GAIN_X2 = 0x01;
	constexpr MCP3422_CONFIG_GAIN_X4 = 0x10;
	constexpr MCP3422_CONFIG_GAIN_X8 = 0x11;

	class tub_sensors
	{
		tub_sensors()
		{
			// Flow switch is directly connected to GPIO 04. Temperature sensor is connected via
			// MCP3422 ADC at address 0x68.
			constexpr unsigned flow_sensor_gpio = 4;

			gpioSetMode(flow_sensor_gpio, PI_INPUT);
			gpioSetPullUpDown(flow_sensor_gpio, PI_PUD_UP);

			adc = i2cOpen(1, 0x68, 0);
			i2cWriteByte(adc,
				MCP2422_CONFIG_CHANNEL_1 |
				MCP2422_CONFIG_CONTINOUS |
				MCP3422_CONFIG_SAMPLE_RATE_4 |
				MCP3422_CONFIG_GAIN_X1
			);
		}

		void sync()
		{

			unsigned char data[4] = { 0, 0, 0, 0 };
			i2cReadDevice(adc, data, sizeof(data));

			if (data[3] & MCP3422_CONFIG_RDY) {
				// Volts per bit. This is 2.048 (Vref) / 2^17.
				constexpr float lsb = 15.625E-6;
				constexpr float gain = 1;

				int value = 0x0001ffff & (
					data[0] << 16 |
					data[1] << 8 |
					data[2]
				);

				// 1-7 are sign bits
				value *= -((data[0] & 0x02) >> 1);

				float voltage = value * lsb / gain;

				// The MCP3422 can read absolute values in the range 0v-2.048v but because the unipi
				// inputs take 0-10v the unipi has an internal voltage divider to map input voltage
				// into this range, with the required coeficient stored in EEPROM.
				float correction = input_coeficient / gain;
				voltage *= correction;

				// Because we are actually supplying 12v to the sensor we have to take into account
				// our own voltage divider.
			}
		}

	private:
		int adc;
		float input_coeficient = 5.564920867f; // TODO: read from EEPROM 0xf0
	};

	class tub_controller {
	public:
		constexpr auto null_timeout = tub_clock::time_point::max();

		void set_settings(controller_settings new_settings)
		{
			settings = new_settings;
		}

		void update()
		{
			if (next_timeout != null_timout && tub_clock::now() >= next_timeout) {
				settings.circulation_mode = circulation_mode::off;
				settings.jets_on = false;
				settings.lights_on = false;

				next_timeout = null_timout;
			}

			relays.circulation_pump(heat_required() || settings.circulation_mode != circulation_mode::none);
			relays.heater(sensors.flow_detected() && heat_required());
			relays.high_speed(settings.circulation_mode != circulation_mode::fast);
			relays.jets(settings.jets_on);
			relays.lights(settings.lights_on);

			relays.flush();
		}

	private:
		bool heat_required()
		{
			auto setpoint = settings.heat_mode == heat_mode::standby
				? settings.standby_setpoint
				: settings.ready_setpoint;

			return sensors.temperature() < setpoint;
		}

		tub_sensors sensors;
		tub_relays relays;
		controller_settings settings;
		tub_clock::time_point next_timeout = null_timout;
	}
}

void main()
{
	gpio_scope lib;

	while (true) {
	}
}
