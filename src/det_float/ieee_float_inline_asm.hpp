// Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
// This file is licensed under The 3-Clause BSD License, with full text available in the LICENSE file.
// Contributors: Sherry Ignatchenko, Victor Istomin, Bobula Dalma, Császár Mátyás

#pragma once

#include <det_float/detail/asm_operations.hpp>
#include <det_float/detail/guidelines.hpp>
#include <det_float/traits.hpp>

#include <bit>
#include <concepts>
#include <cstdint>
#include <limits>
#include <type_traits>

namespace det_float {

/**
 * @brief SIMD-based deterministic float implementation
 */
class ieee_float_inline_asm {
	detail::asm_float_t data = detail::ieee_asm_from_float(0.f);

	/// The raw CPU type. When it is float, the public constructor covers it
	template <typename SimdFloat>
		requires(std::is_same_v<SimdFloat, detail::asm_float_t> && !std::is_same_v<SimdFloat, float>)
	constexpr ieee_float_inline_asm(SimdFloat xmm) noexcept : data(xmm) {
	}

public:
	[[nodiscard]] constexpr float to_float() const noexcept {
		return detail::ieee_asm_to_float(data);
	}

	constexpr ieee_float_inline_asm() noexcept = default;

	constexpr ieee_float_inline_asm(float f) noexcept : data(detail::ieee_asm_from_float(f)) {}

	[[nodiscard]] static constexpr ieee_float_inline_asm from_bits(uint32_t bits) noexcept {
		return detail::ieee_asm_from_bits(bits);
	}

	[[nodiscard]] constexpr uint32_t to_bits() const noexcept {
		return detail::ieee_asm_to_bits(data);
	}

	/// Truncates toward zero. A value that does not fit gives the nearest limit of T, and NaN gives 0
	template <std::integral T>
		requires(!std::same_as<T, bool> && sizeof(T) <= sizeof(int64_t))
	[[nodiscard]] constexpr explicit operator T() const noexcept;

	[[nodiscard]] constexpr ieee_float_inline_asm operator+(ieee_float_inline_asm other) const noexcept {
		return detail::ieee_add_float(data, other.data);
	}

	[[nodiscard]] constexpr ieee_float_inline_asm operator-(ieee_float_inline_asm other) const noexcept {
		return detail::ieee_subtract_float(data, other.data);
	}

	[[nodiscard]] constexpr ieee_float_inline_asm operator*(ieee_float_inline_asm other) const noexcept {
		return detail::ieee_multiply_float(data, other.data);
	}

	[[nodiscard]] constexpr ieee_float_inline_asm operator/(ieee_float_inline_asm other) const noexcept {
		return detail::ieee_divide_float(data, other.data);
	}

	constexpr ieee_float_inline_asm& operator+=(ieee_float_inline_asm other) noexcept {
		return *this = detail::ieee_add_float(data, other.data);
	}

	constexpr ieee_float_inline_asm& operator-=(ieee_float_inline_asm other) noexcept {
		return *this = detail::ieee_subtract_float(data, other.data);
	}

	constexpr ieee_float_inline_asm& operator*=(ieee_float_inline_asm other) noexcept {
		return *this = detail::ieee_multiply_float(data, other.data);
	}

	constexpr ieee_float_inline_asm& operator/=(ieee_float_inline_asm other) noexcept {
		return *this = detail::ieee_divide_float(data, other.data);
	}

	[[nodiscard]] constexpr bool operator<(ieee_float_inline_asm other) const noexcept {
		return detail::ieee_cmp_lt_float(data, other.data);
	}

	[[nodiscard]] constexpr bool operator<=(ieee_float_inline_asm other) const noexcept {
		return detail::ieee_cmp_le_float(data, other.data);
	}

	[[nodiscard]] constexpr bool operator==(ieee_float_inline_asm other) const noexcept {
		return detail::ieee_cmp_eq_float(data, other.data);
	}

	[[nodiscard]] constexpr bool operator>(ieee_float_inline_asm other) const noexcept {
		return other < *this;
	}

	[[nodiscard]] constexpr bool operator>=(ieee_float_inline_asm other) const noexcept {
		return other <= *this;
	}

	[[nodiscard]] constexpr ieee_float_inline_asm operator-() const noexcept {
		return ieee_float_inline_asm(detail::ieee_neg_float(data));
	}
};

template <>
struct fp_traits<ieee_float_inline_asm> {
	static constexpr int significant_bit_count = 23;
	static constexpr int32_t exponent_bias = 127;
	static constexpr uint32_t sign_mask = 0x8000'0000;
	static constexpr uint32_t exponent_mask = 0x7f80'0000;
	static constexpr uint32_t significand_mask = 0x007f'ffff;

	[[nodiscard]] static constexpr int32_t get_exp(ieee_float_inline_asm val) noexcept {
		return int32_t((val.to_bits() & exponent_mask) >> significant_bit_count) - exponent_bias;
	}

	[[nodiscard]] static constexpr int32_t get_mantissa(ieee_float_inline_asm val) noexcept {
		const bool is_normal = get_exp(val) > -exponent_bias;
		const int32_t magnitude = (val.to_bits() & significand_mask) | uint32_t(is_normal) << significant_bit_count;
		return (val.to_bits() & sign_mask) != 0 ? -magnitude : magnitude;
	}

	static constexpr bool set_exp(ieee_float_inline_asm& val, int exp) noexcept {
		DET_FLOAT_ASSUMERT(exp >= -exponent_bias && exp <= exponent_bias);
		if (exp < -exponent_bias || exp > exponent_bias)
			return false;

		const uint32_t exponent_bits = uint32_t(exp + exponent_bias) << significant_bit_count;
		val = ieee_float_inline_asm::from_bits((val.to_bits() & ~exponent_mask) | exponent_bits);
		return true;
	}

	/// Undefined when the value does not fit. The conversion operator of the class handles every value
	[[nodiscard]] static constexpr int64_t fp2int64(ieee_float_inline_asm val) noexcept {
		return int64_t(val.to_float());
	}

	[[nodiscard]] static constexpr bool equal_to_zero(ieee_float_inline_asm val) noexcept {
		return (val.to_bits() & ~sign_mask) == 0;
	}
};

template <std::integral T>
	requires(!std::same_as<T, bool> && sizeof(T) <= sizeof(int64_t))
constexpr ieee_float_inline_asm::operator T() const noexcept {
	using limits = std::numeric_limits<T>;
	using traits = fp_traits<ieee_float_inline_asm>;
	// One past max(): a float cannot represent max() itself for the wide types
	constexpr uint32_t upper_limit_bits = std::bit_cast<uint32_t>(float(limits::max() / 2 + 1) * 2.f);

	const uint32_t bits = to_bits();

	// The bits of floats without a sign have the order of their values, with infinity and NaN at the end. One integer
	// compare therefore finds every value that does not fit. For an unsigned T, the sign bit rejects negative values
	if ((std::signed_integral<T> ? bits & ~traits::sign_mask : bits) < upper_limit_bits) [[likely]]
		return T(to_float());
	if ((bits & ~traits::sign_mask) > traits::exponent_mask) // NaN
		return 0;
	return (bits & traits::sign_mask) != 0 ? limits::min() : limits::max();
}

} // namespace det_float

/// The properties such as digits and has_infinity are those of float. The values come from bits, because fast math
/// makes the infinity and the NaN of float undefined
template <>
class std::numeric_limits<det_float::ieee_float_inline_asm> : public std::numeric_limits<float> {
	using fp = det_float::ieee_float_inline_asm;

public:
	[[nodiscard]] static constexpr fp min() noexcept { return fp::from_bits(0x0080'0000); }
	[[nodiscard]] static constexpr fp lowest() noexcept { return fp::from_bits(0xff7f'ffff); }
	[[nodiscard]] static constexpr fp max() noexcept { return fp::from_bits(0x7f7f'ffff); }
	[[nodiscard]] static constexpr fp epsilon() noexcept { return fp::from_bits(0x3400'0000); }
	[[nodiscard]] static constexpr fp round_error() noexcept { return fp::from_bits(0x3f00'0000); }
	[[nodiscard]] static constexpr fp infinity() noexcept { return fp::from_bits(0x7f80'0000); }
	[[nodiscard]] static constexpr fp quiet_NaN() noexcept { return fp::from_bits(0x7fc0'0000); }
	[[nodiscard]] static constexpr fp signaling_NaN() noexcept { return fp::from_bits(0x7fa0'0000); }
	[[nodiscard]] static constexpr fp denorm_min() noexcept { return fp::from_bits(0x0000'0001); }
};
