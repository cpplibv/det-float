// Project: det-float, File: src/det_float/math/detail/utils.hpp

// Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
// This file is licensed under The 3-Clause BSD License, with full text available in the LICENSE file.
// Contributors: Sherry Ignatchenko, Serhii Iliukhin, Bobula Dalma
#pragma once

#include <det_float/traits.hpp>

#include <bit>
#include <cstdint>

namespace det_float::detail {
/// Keeps the high bits of a float. The square of the result, and its product with a similar number, are exact
inline constexpr uint32_t high_bits_mask = 0xffff'f000;

/// Names a bit pattern by its value. The bits of positive floats have the order of their values
[[nodiscard]] consteval uint32_t bits_of_float(float value) noexcept {
	return std::bit_cast<uint32_t>(value);
}

/// value / 2^bit_count, rounded to nearest with ties to even
[[nodiscard]] constexpr uint64_t shift_right_to_nearest(uint64_t value, int bit_count) noexcept {
	if (bit_count <= 0)
		return value;
	if (bit_count > 64)
		return 0;
	const uint64_t half = uint64_t(1) << (bit_count - 1);
	const uint64_t rest = value & (2 * half - 1);
	const uint64_t quotient = value >> (bit_count - 1) >> 1;
	return quotient + uint64_t(rest > half || (rest == half && quotient % 2 == 1));
}

/// The nearest float to significand * 2^exponent, ties to even. Requires significand != 0.
/// With 26 bits or more, the lowest bit can stand for a nonzero rest below it
template <typename fp>
[[nodiscard]] constexpr fp nearest_float(uint64_t significand, int exponent) noexcept {
	using traits = fp_traits<fp>;
	constexpr int min_exponent = 1 - traits::exponent_bias - traits::significant_bit_count; // Of the smallest subnormal
	constexpr int infinity_exponent = int(traits::exponent_mask >> traits::significant_bit_count);

	const int normal_dropped_bit_count = std::bit_width(significand) - (traits::significant_bit_count + 1);
	const int subnormal_dropped_bit_count = min_exponent - exponent;
	const int dropped_bit_count = normal_dropped_bit_count > subnormal_dropped_bit_count ? normal_dropped_bit_count : subnormal_dropped_bit_count;
	const uint64_t mantissa = dropped_bit_count < 0 ? significand << -dropped_bit_count : shift_right_to_nearest(significand, dropped_bit_count);

	// The highest bit of a normal mantissa adds 1 to the exponent, and so does a carry of the rounding
	const int lower_exponent = exponent + dropped_bit_count - min_exponent;
	if (lower_exponent >= infinity_exponent - 1) [[unlikely]]
		return fp::from_bits(traits::exponent_mask);
	return fp::from_bits((uint32_t(lower_exponent) << traits::significant_bit_count) + uint32_t(mantissa));
}

/// Negates value when the lowest bit of is_negative is set. No condition, because a CPU cannot predict random signs
template <typename fp>
[[nodiscard]] constexpr fp negate_if(fp value, uint32_t is_negative) noexcept {
	return fp::from_bits(value.to_bits() ^ (is_negative & 1) * fp_traits<fp>::sign_mask);
}

template <typename fp>
[[nodiscard]] constexpr fp divide_by_zero_result(uint32_t sign) noexcept {
	using traits = fp_traits<fp>;
	// From bits, because fast math makes the infinity of float undefined
	return fp::from_bits(sign * traits::sign_mask + traits::exponent_mask);
}
} // namespace det_float::detail
