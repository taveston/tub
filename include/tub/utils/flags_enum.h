#pragma once

namespace tub::utils {
	template <class EnumType, class Underlying = int>
	class flags_enum {
	private:
		Underlying value = 0;

	protected:
		constexpr flags_enum(int value) : value(value) {}

	public:
		using underlying_type = Underlying;

		flags_enum(const flags_enum&) = default;
		flags_enum& operator=(const flags_enum&) = default;

		friend constexpr EnumType operator&(EnumType a, EnumType b) { return EnumType(a.value & b.value); }
		friend constexpr EnumType operator|(EnumType a, EnumType b) { return EnumType(a.value | b.value); }
		friend constexpr EnumType operator^(EnumType a, EnumType b) { return EnumType(a.value ^ b.value); }
		friend constexpr EnumType operator~(EnumType it) { return EnumType(~it.value); }

		friend constexpr EnumType& operator&=(EnumType& a, EnumType b) { return (a = a & b); }
		friend constexpr EnumType& operator|=(EnumType& a, EnumType b) { return (a = a | b); }
		friend constexpr EnumType& operator^=(EnumType& a, EnumType b) { return (a = a ^ b); }

		constexpr operator bool() const { return value != 0; }
	};
}
