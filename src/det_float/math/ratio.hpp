// Project: det-float, File: src/det_float/math/ratio.hpp

// Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
// This file is licensed under The 3-Clause BSD License, with full text available in the LICENSE file.
// Contributors: Bobula Dalma

#pragma once

#include <det_float/detail/guidelines.hpp>
#include <det_float/math/decompose.hpp>
#include <det_float/math/detail/utils.hpp>
#include <det_float/traits.hpp>

#include <bit>
#include <cstdint>

namespace det_float {
/// Nearest float to numerator / denominator, ties to even. Requires denominator != 0. A zero is never negative
template <typename fp, detail::convertible_integer N, detail::convertible_integer D>
[[nodiscard]] constexpr fp from_ratio(N numerator, D denominator) noexcept {
	DET_FLOAT_ASSUMERT(denominator != 0);
	if (numerator == 0)
		return fp::from_bits(0);

	const bool is_negative = (numerator < 0) != (denominator < 0);
	const uint64_t n_magnitude = numerator < 0 ? 0 - uint64_t(numerator) : uint64_t(numerator);
	const uint64_t d_magnitude = denominator < 0 ? 0 - uint64_t(denominator) : uint64_t(denominator);
	const int n_shift = std::countl_zero(n_magnitude);
	const int d_shift = std::countl_zero(d_magnitude);
	uint64_t n = n_magnitude << n_shift;
	const uint64_t d = d_magnitude << d_shift;

	// The quotient n / d is in (1/2, 2). In units of 2^-32, it has 32 or 33 bits
	const bool is_one_or_more = n >= d;
	if (is_one_or_more)
		n -= d;

	// One step of a long division with digits of 32 bits: the first digit of the divisor gives an estimate of the
	// quotient, which is at most 2 too large. A single 128-bit division is not portable
	const uint64_t d_high = d >> 32;
	const uint64_t d_low = d & 0xffff'ffff;
	uint64_t quotient = n / d_high;
	uint64_t rest = n % d_high;
	while (rest <= 0xffff'ffff && quotient * d_low > rest << 32) {
		--quotient;
		rest += d_high;
	}
	const bool has_rest = quotient * d_low != rest << 32;

	const uint64_t significand = uint64_t(is_one_or_more) << 32 | quotient | uint64_t(has_rest);
	return detail::negate_if(detail::nearest_float<fp>(significand, d_shift - n_shift - 32), is_negative);
}

struct float_ratio {
	int64_t numerator;
	uint64_t denominator;
};

/// The integers with value == numerator / denominator, in lowest terms. The denominator is a power of 2.
/// Exact from 2^-40 on. A smaller value rounds to a multiple of 2^-63, ties to even.
/// Requires -2^63 <= value < 2^63
template <typename fp>
[[nodiscard]] constexpr float_ratio to_ratio(fp value) noexcept {
	using traits = fp_traits<fp>;
	constexpr int max_exponent = 63 - traits::significant_bit_count;
	constexpr int max_denominator_exponent = 63;

	const auto [mantissa, exponent] = decompose(value);
	DET_FLOAT_ASSUMERT(exponent < max_exponent || (exponent == max_exponent && mantissa == -int32_t(traits::significand_mask + 1)));
	if (exponent >= 0)
		return {int64_t(mantissa) << exponent, 1};

	const auto magnitude = uint64_t(mantissa < 0 ? -mantissa : mantissa);
	const uint64_t rounded = detail::shift_right_to_nearest(magnitude, -exponent - max_denominator_exponent);
	const int denominator_exponent = -exponent < max_denominator_exponent ? -exponent : max_denominator_exponent;
	const int zero_count = std::countr_zero(rounded);
	const int common_exponent = zero_count < denominator_exponent ? zero_count : denominator_exponent;
	const auto numerator = int64_t(rounded >> common_exponent);
	return {mantissa < 0 ? -numerator : numerator, uint64_t(1) << (denominator_exponent - common_exponent)};
}

/// The ratio value / 1, for code that takes floats and integers. Requires value < 2^63
template <detail::convertible_integer N>
[[nodiscard]] constexpr float_ratio to_ratio(N value) noexcept {
	DET_FLOAT_ASSUMERT(value < 0 || uint64_t(value) <= uint64_t(INT64_MAX));
	return {int64_t(value), 1};
}
} // namespace det_float
