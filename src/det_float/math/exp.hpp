// Project: det-float, File: src/det_float/math/exp.hpp

// Single-precision e^x function.
//
// Copyright (c) 2017-2018, Arm Limited.
// SPDX-License-Identifier: MIT

// Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
// This file is licensed under The 3-Clause BSD License, with full text available in the LICENSE file.
// Contributors: Sherry Ignatchenko, Serhii Iliukhin, Bobula Dalma
#pragma once

#include <det_float/traits.hpp>

#include <cstdint>

namespace det_float::detail {
/// Below 2^-25, the nearest float to exp(x) is 1
inline constexpr uint32_t min_exp_magnitude = 0x3300'0000;
/// The largest x with a finite exp(x), about 88.72
inline constexpr uint32_t max_exp_magnitude = 0x42b1'7217;
/// The magnitude of the smallest x with an exp(x) that does not round to 0, about -103.97
inline constexpr uint32_t max_negative_exp_magnitude = 0x42cf'f1b4;

/// log2(e) in units of 2^-38, rounded to nearest
inline constexpr uint64_t log2_e = 0x5c'551d'94ae;

inline constexpr int exp_table_bits = 5;
/// 2^(i / 32) in units of 2^-62
inline constexpr uint64_t exp_table[1 << exp_table_bits] = {
		0x4000'0000'0000'0000, 0x4166'c34c'5615'd0ec, 0x42d5'61b3'e624'3d8a, 0x444c'0740'496d'4294,
		0x45ca'e0f1'f545'eb73, 0x4752'1cc5'a2e6'a9e0, 0x48e1'e9b9'd588'e19b, 0x4a7a'77d4'7f7b'84b1,
		0x4c1b'f828'c6dc'54b8, 0x4dc6'9cdc'eaa7'2a9c, 0x4f7a'9930'48d0'88d7, 0x5138'2181'8624'b40c,
		0x52ff'6b54'd8a8'9c75, 0x54d0'ad5a'753e'077c, 0x56ac'1f75'2150'a563, 0x5891'fac0'e956'12c8,
		0x5a82'7999'fcef'3242, 0x5c7d'd7a3'b17d'cf75, 0x5e84'51cf'ac06'1b5f, 0x6096'2665'3338'4a2b,
		0x62b3'9508'aa83'6d6f, 0x64dc'dec3'3717'93d1, 0x6712'460a'8fc2'4072, 0x6954'0ec8'f895'722d,
		0x6ba2'7e65'6b4e'b57a, 0x6dfd'dbcb'ed79'1bab, 0x7066'6f76'154a'7089, 0x72dc'8373'be41'a454,
		0x7560'6373'ee92'1c97, 0x77f2'5ccd'ee6d'7ae6, 0x7a92'be8a'9243'6616, 0x7d41'd96d'b915'019d};

/// The product of two fractions in units of 2^-32
[[nodiscard]] constexpr uint32_t multiply_fractions(uint32_t a, uint32_t b) noexcept {
	return uint32_t(uint64_t(a) * b >> 32);
}
} // namespace det_float::detail

namespace det_float {
template <typename fp>
[[nodiscard]] constexpr fp exp(fp x) noexcept {
	using traits = fp_traits<fp>;
	const uint32_t bits = x.to_bits();
	const uint32_t magnitude = bits & ~traits::sign_mask;
	const uint32_t sign = uint32_t(bits != magnitude);

	if (magnitude - detail::min_exp_magnitude > detail::max_exp_magnitude - detail::min_exp_magnitude) [[unlikely]] {
		if (magnitude < detail::min_exp_magnitude)
			return fp(1.f);
		if (magnitude > traits::exponent_mask) // NaN
			return x + x;
		if (sign == 0)
			return fp::from_bits(traits::exponent_mask);
		if (magnitude > detail::max_negative_exp_magnitude)
			return fp(0.f);
	}

	// x * log2(e) in units of 2^-55. The largest one is about 150, so it has space for the sign
	constexpr int fraction_bits = 55;
	constexpr int max_exponent = 6;
	const int exponent = int(magnitude >> traits::significant_bit_count) - traits::exponent_bias;
	const uint32_t significand = (magnitude & traits::significand_mask) | (traits::significand_mask + 1);
	const uint64_t distance = significand * detail::log2_e >> (max_exponent - exponent);
	// The negation has no condition on purpose: Clang needs up to twice as long with one
	const uint64_t power = (distance ^ (0 - uint64_t(sign))) + sign;

	// exp(x) = 2^integer * 2^(index / 32) * 2^(rest / 32), with the rest in units of 2^-32
	const int integer = int(int64_t(power) >> fraction_bits);
	const uint32_t index = uint32_t(power >> (fraction_bits - detail::exp_table_bits)) % (1 << detail::exp_table_bits);
	const uint32_t rest = uint32_t(power >> (fraction_bits - detail::exp_table_bits - 32));

	// 32 * (2^(rest / 32) - 1). The coefficients interpolate the function at the Chebyshev nodes, with an error below 2^-26
	const uint32_t growth = detail::multiply_fractions(rest, 0xb172'181f + detail::multiply_fractions(rest, 0x01eb'f916 + detail::multiply_fractions(rest, 0x0003'94cd)));
	const uint64_t scale = detail::exp_table[index];
	const uint64_t mantissa = scale + ((scale >> 32) * growth >> detail::exp_table_bits);

	// The highest bit of the significand adds 1 to the exponent, and so does a carry of the rounding
	const auto round = [mantissa](int dropped_bit_count) {
		return uint32_t((mantissa + (uint64_t(1) << (dropped_bit_count - 1))) >> dropped_bit_count);
	};
	constexpr int normal_dropped_bit_count = 62 - traits::significant_bit_count;
	const int lower_exponent = integer + traits::exponent_bias - 1;
	if (lower_exponent < 0) [[unlikely]] // A subnormal result has fewer bits
		return fp::from_bits(round(normal_dropped_bit_count - lower_exponent));
	return fp::from_bits((uint32_t(lower_exponent) << traits::significant_bit_count) + round(normal_dropped_bit_count));
}
} // namespace det_float
