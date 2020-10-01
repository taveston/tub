#pragma once

namespace tub
{
	enum class pump_speed : short {
		off = 0,
		normal,
		rapid
	};

	// Represents the manual activation state, analogous to the switches on the topside control
	// panel.
	struct user_controls {
		pump_speed flow = pump_speed::off;
		pump_speed jets = pump_speed::off;

		inline friend bool operator==(user_controls a, user_controls b) {
			return a.flow == b.flow && a.jets == b.jets;
		}

		inline friend bool operator!=(user_controls a, user_controls b) {
			return !(a == b);
		}
	};
}
