#pragma once

namespace tub
{
	enum class circulation_mode {
		off = 0,
		slow,
		fast
	};

	enum class heat_mode {
		standby = 0,
		ready
	};

	constexpr float minimum_temperature() { return 6; }
	constexpr float maximum_temperature() { return 43; }
}
