// Project: det-float, File: src/det_float/ieee_float_inline_asm.hpp

// Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
// This file is licensed under The 3-Clause BSD License, with full text available in the LICENSE file.
// Contributors: Sherry Ignatchenko, Victor Istomin, Bobula Dalma, Császár Mátyás

#pragma once

#include <det_float/detail/asm_operations.hpp>
#include <det_float/detail/ieee_double_inline_asm.hpp>
#include <det_float/traits.hpp>

#include <bit>
#include <concepts>
#include <cstdint>
#include <limits>
#include <numbers>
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

	/// Accepts every type that converts to float implicitly, and gives the nearest float, with ties to even.
	/// Not a template on purpose: the caller then converts to float, so the compiler gives the same warnings there as for float
	constexpr ieee_float_inline_asm(float value) noexcept : data(detail::ieee_asm_from_float(value)) {}

	/// The same conversion without a warning, because the caller asks for it: fp(value)
	template <typename T>
		requires std::is_arithmetic_v<T>
	constexpr explicit ieee_float_inline_asm(T value) noexcept : ieee_float_inline_asm(static_cast<float>(value)) {}

	[[nodiscard]] static constexpr ieee_float_inline_asm from_bits(uint32_t bits) noexcept {
		return detail::ieee_asm_from_bits(bits);
	}

	[[nodiscard]] constexpr uint32_t to_bits() const noexcept {
		return detail::ieee_asm_to_bits(data);
	}

	/// Truncates toward zero. A value that does not fit gives the nearest limit of T, and NaN gives 0
	template <detail::convertible_integer T>
	[[nodiscard]] constexpr explicit operator T() const noexcept;

	/// The conversions to other types are explicit on purpose: std::sin(x) would otherwise silently calculate in float, and
	/// condition ? x : 0.f would be ambiguous
	template <std::floating_point T>
	[[nodiscard]] constexpr explicit operator T() const noexcept {
		return static_cast<T>(to_float());
	}

	/// False for 0 and -0 only. Tests the bits, because fast math can take a NaN for 0
	[[nodiscard]] constexpr explicit operator bool() const noexcept {
		return (to_bits() & 0x7fff'ffff) != 0;
	}

	// Friends, so that both operands can convert: 2 * x
	[[nodiscard]] friend constexpr ieee_float_inline_asm operator+(ieee_float_inline_asm a, ieee_float_inline_asm b) noexcept {
		return detail::ieee_add_float(a.data, b.data);
	}

	[[nodiscard]] friend constexpr ieee_float_inline_asm operator-(ieee_float_inline_asm a, ieee_float_inline_asm b) noexcept {
		return detail::ieee_subtract_float(a.data, b.data);
	}

	[[nodiscard]] friend constexpr ieee_float_inline_asm operator*(ieee_float_inline_asm a, ieee_float_inline_asm b) noexcept {
		return detail::ieee_multiply_float(a.data, b.data);
	}

	[[nodiscard]] friend constexpr ieee_float_inline_asm operator/(ieee_float_inline_asm a, ieee_float_inline_asm b) noexcept {
		return detail::ieee_divide_float(a.data, b.data);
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

	[[nodiscard]] friend constexpr bool operator<(ieee_float_inline_asm a, ieee_float_inline_asm b) noexcept {
		return detail::ieee_cmp_lt_float(a.data, b.data);
	}

	[[nodiscard]] friend constexpr bool operator<=(ieee_float_inline_asm a, ieee_float_inline_asm b) noexcept {
		return detail::ieee_cmp_le_float(a.data, b.data);
	}

	[[nodiscard]] friend constexpr bool operator==(ieee_float_inline_asm a, ieee_float_inline_asm b) noexcept {
		return detail::ieee_cmp_eq_float(a.data, b.data);
	}

	[[nodiscard]] friend constexpr bool operator>(ieee_float_inline_asm a, ieee_float_inline_asm b) noexcept {
		return b < a;
	}

	[[nodiscard]] friend constexpr bool operator>=(ieee_float_inline_asm a, ieee_float_inline_asm b) noexcept {
		return b <= a;
	}

	constexpr ieee_float_inline_asm& operator++() noexcept {
		return *this += 1.f;
	}

	constexpr ieee_float_inline_asm& operator--() noexcept {
		return *this -= 1.f;
	}

	constexpr ieee_float_inline_asm operator++(int) noexcept {
		const ieee_float_inline_asm previous = *this;
		++*this;
		return previous;
	}

	constexpr ieee_float_inline_asm operator--(int) noexcept {
		const ieee_float_inline_asm previous = *this;
		--*this;
		return previous;
	}

	[[nodiscard]] constexpr ieee_float_inline_asm operator+() const noexcept {
		return *this;
	}

	[[nodiscard]] constexpr ieee_float_inline_asm operator-() const noexcept {
		return ieee_float_inline_asm(detail::ieee_neg_float(data));
	}
};

template <>
struct fp_traits<ieee_float_inline_asm> {
	using intermediate_type = detail::ieee_double_inline_asm;

	static constexpr int significant_bit_count = 23;
	static constexpr int32_t exponent_bias = 127;
	static constexpr uint32_t sign_mask = 0x8000'0000;
	static constexpr uint32_t exponent_mask = 0x7f80'0000;
	static constexpr uint32_t significand_mask = 0x007f'ffff;

	[[nodiscard]] static constexpr int32_t get_exp(ieee_float_inline_asm val) noexcept {
		return int32_t((val.to_bits() & exponent_mask) >> significant_bit_count) - exponent_bias;
	}

	[[nodiscard]] static constexpr bool equal_to_zero(ieee_float_inline_asm val) noexcept {
		return (val.to_bits() & ~sign_mask) == 0;
	}

	[[nodiscard]] static ieee_float_inline_asm sqrt(ieee_float_inline_asm val) noexcept {
		return detail::ieee_asm_to_float(detail::ieee_sqrt_float(detail::ieee_asm_from_float(val.to_float())));
	}
};

template <detail::convertible_integer T>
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

// The constants of std::numbers, each as the nearest float
template <>
inline constexpr det_float::ieee_float_inline_asm std::numbers::e_v<det_float::ieee_float_inline_asm> = std::numbers::e_v<float>;
template <>
inline constexpr det_float::ieee_float_inline_asm std::numbers::log2e_v<det_float::ieee_float_inline_asm> = std::numbers::log2e_v<float>;
template <>
inline constexpr det_float::ieee_float_inline_asm std::numbers::log10e_v<det_float::ieee_float_inline_asm> = std::numbers::log10e_v<float>;
template <>
inline constexpr det_float::ieee_float_inline_asm std::numbers::pi_v<det_float::ieee_float_inline_asm> = std::numbers::pi_v<float>;
template <>
inline constexpr det_float::ieee_float_inline_asm std::numbers::inv_pi_v<det_float::ieee_float_inline_asm> = std::numbers::inv_pi_v<float>;
template <>
inline constexpr det_float::ieee_float_inline_asm std::numbers::inv_sqrtpi_v<det_float::ieee_float_inline_asm> = std::numbers::inv_sqrtpi_v<float>;
template <>
inline constexpr det_float::ieee_float_inline_asm std::numbers::ln2_v<det_float::ieee_float_inline_asm> = std::numbers::ln2_v<float>;
template <>
inline constexpr det_float::ieee_float_inline_asm std::numbers::ln10_v<det_float::ieee_float_inline_asm> = std::numbers::ln10_v<float>;
template <>
inline constexpr det_float::ieee_float_inline_asm std::numbers::sqrt2_v<det_float::ieee_float_inline_asm> = std::numbers::sqrt2_v<float>;
template <>
inline constexpr det_float::ieee_float_inline_asm std::numbers::sqrt3_v<det_float::ieee_float_inline_asm> = std::numbers::sqrt3_v<float>;
template <>
inline constexpr det_float::ieee_float_inline_asm std::numbers::inv_sqrt3_v<det_float::ieee_float_inline_asm> = std::numbers::inv_sqrt3_v<float>;
template <>
inline constexpr det_float::ieee_float_inline_asm std::numbers::egamma_v<det_float::ieee_float_inline_asm> = std::numbers::egamma_v<float>;
template <>
inline constexpr det_float::ieee_float_inline_asm std::numbers::phi_v<det_float::ieee_float_inline_asm> = std::numbers::phi_v<float>;
