#pragma once
#include "tub/utils/flags_enum.h"

namespace tub
{
	struct input_flags : utils::flags_enum<input_flags> {
		constexpr input_flags(underlying_type value = 0) : flags_enum(value) { }
	};

	struct output_flags : utils::flags_enum<output_flags> {
		constexpr output_flags(underlying_type value = 0) : flags_enum(value) { }
	};

	struct device_faults : utils::flags_enum<device_faults> {
		constexpr device_faults(underlying_type value = 0) : flags_enum(value) { }
	};

	inline constexpr input_flags flow_detected(0x01);
	inline constexpr input_flags heater_active(0x02);
	inline constexpr input_flags jets_active(0x04);
	inline constexpr input_flags flow_active_normal(0x08);
	inline constexpr input_flags flow_active_rapid(0x10);
	inline constexpr input_flags flow_active = flow_active_normal | flow_active_rapid;
	inline constexpr input_flags sensors_ready(0x20);

	inline constexpr output_flags activate_heater(0x01);
	inline constexpr output_flags activate_flow(0x02);
	inline constexpr output_flags activate_rapid_flow(0x04);
	inline constexpr output_flags activate_jets(0x08);
	inline constexpr output_flags under_temperature(0x10);
	inline constexpr output_flags filtration_cycle(0x20);

	// No flow is detected some time after switching on the circulation pump, indicating that
	// circulation pump is not functioning or the flow switch is stuck open. The heater will
	// not activate in this state.
	inline constexpr device_faults no_flow_fault(0x01);

	// Flow is detected some time after the circulation pump was switched off, indicating that
	// the flow switch is stuck shut, or the circulation pump is running when it should not be.
	inline constexpr device_faults flow_switch_fault(0x02);

	// The temperature measured at the heating element has exceeded the maximum allowed value.
	// The heater will not activate in this state. This could happen if the ambient temperature
	// is very high, or if water is not flowing through the heater while it is switched on. The
	// flow switch should prevent this from happening unless both it and the circulation
	// pump have failed, or the heater is jammed on.
	inline constexpr device_faults overheat_fault(0x04);

	// The temperature measured at the heating element has significantly exceeded the maximum
	// allowed value. It is very likely the heater is jammed. This is an extremely serious
	// problem!
	inline constexpr device_faults critical_overheat_fault(0x08);

};
