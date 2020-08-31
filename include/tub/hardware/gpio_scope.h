#pragma once
#include <atomic>
#include <pigpio.h>

namespace tub
{
	class gpio_scope {
	public:
		gpio_scope()
		{
			if (refs()++ == 0) {
				gpioInitialise();
			}
		}

		~gpio_scope()
		{
			if (--refs() == 0) {
				gpioTerminate();
			}
		}

	private:
		static std::atomic_int& refs() {
			static std::atomic_int count = 0;
			return count;
		}
	};
}
