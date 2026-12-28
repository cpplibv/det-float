// Project: det-float, File: src/det_float/math/detail/angle_reduction.hpp

// Argument reduction of sin, cos and tan. Up to 2^28 * pi/2, it is the one of __rem_pio2f.c in musl:
// ====================================================
// Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
//
// Developed at SunPro, a Sun Microsystems, Inc. business.
// Permission to use, copy, modify, and distribute this
// software is freely granted, provided that this notice
// is preserved.
// ====================================================

// Above, it follows reduce_large of sincosf.h in the Arm Optimized Routines:
//
// Copyright (c) 2018-2021, Arm Limited.
// SPDX-License-Identifier: MIT OR Apache-2.0 WITH LLVM-exception

// Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
// This file is licensed under The 3-Clause BSD License, with full text available in the LICENSE file.
// Contributors: Sherry Ignatchenko, Serhii Iliukhin, Bobula Dalma

#pragma once

#include <det_float/traits.hpp>

#include <array>
#include <cstddef>
#include <cstdint>

namespace det_float::detail {
/// The angle quadrant * pi/2 + distance. The distance is at most about pi/4
template <typename fp>
struct reduced_angle {
	/// Only the lowest 2 bits count
	uint32_t quadrant;
	fp_traits<fp>::intermediate_type distance;
};

/// Element i holds the 32 bits of 2/pi that start at bit 8 * i - 32. Bits before the first one are 0
inline constexpr auto two_over_pi_from_byte = [] {
	constexpr uint32_t words[] = {0, 0xa2f9'836e, 0x4e44'1529, 0xfc27'57d1, 0xf534'ddc0, 0xdb62'9599, 0x3c43'9041, 0xfe51'63ab};
	// The largest float starts at byte 16 and also needs the elements 4 and 8 bytes later
	std::array<uint32_t, 25> table = {};
	for (std::size_t i = 0; i < table.size(); ++i) {
		const uint64_t bits = uint64_t(words[i / 4]) << 32 | words[i / 4 + 1];
		table[i] = uint32_t(bits << (i % 4 * 8) >> 32);
	}
	return table;
}();

/// The largest float below pi/4
inline constexpr uint32_t max_unreduced_magnitude = 0x3f49'0fda;
/// 2^28 * pi/2. From here on, the products in reduce_medium_angle are not exact
inline constexpr uint32_t min_large_magnitude = 0x4dc9'0fdb;

/// Subtracts the nearest multiple of pi/2 in two steps. The first product is exact: pi/2 has 25 bits there
template <typename fp>
[[nodiscard]] constexpr reduced_angle<fp> reduce_medium_angle(fp x) noexcept {
	using intermediate = fp_traits<fp>::intermediate_type;
	constexpr double two_over_pi = 0x1.45f306dc9c883p-1;
	constexpr double half_pi_head = 0x1.921fb5p0;
	constexpr double half_pi_tail = 0x1.110b4611a6263p-26;
	// The sum with it rounds to an integer, which is then in the lowest bits
	constexpr double rounding_shift = 0x1.8p52;

	const intermediate angle = x.to_float();
	const intermediate shifted_quadrant = angle * two_over_pi + rounding_shift;
	const intermediate quadrant = shifted_quadrant - rounding_shift;
	return {uint32_t(shifted_quadrant.to_bits()), angle - quadrant * half_pi_head - quadrant * half_pi_tail};
}

/// Payne-Hanek reduction in integers, for a finite x from min_large_magnitude on
template <typename fp>
[[nodiscard]] constexpr reduced_angle<fp> reduce_large_angle(fp x) noexcept {
	using traits = fp_traits<fp>;
	const int exponent = traits::get_exp(x);
	const uint32_t significand = (x.to_bits() & traits::significand_mask) | (traits::significand_mask + 1);

	// The product of the angle and 96 bits of 2/pi, in units of 2^-62 quadrants. The bits of 2/pi before these 96 add
	// only multiples of 4 quadrants, so they do not matter, and neither does the overflow
	const uint32_t first_bit = uint32_t(exponent + 7);
	const uint32_t* const two_over_pi = &two_over_pi_from_byte[first_bit / 8];
	const uint32_t factor = significand << (first_bit % 8);
	const uint64_t quadrants = (uint64_t(factor * two_over_pi[0]) << 32) + uint64_t(factor) * two_over_pi[4] +
			(uint64_t(factor) * two_over_pi[8] >> 32);

	constexpr int quadrant_shift = 62;
	const uint64_t nearest_quadrant = (quadrants + (uint64_t(1) << (quadrant_shift - 1))) >> quadrant_shift;
	// Enough bits are correct: the missing bits of 2/pi change the distance by less than 2, and the smallest distance of
	// all floats is 4'740'787'315, for 0x6f79'be45
	const int64_t distance = int64_t(quadrants - (nearest_quadrant << quadrant_shift));

	constexpr double half_pi_per_unit = 0x1.921fb54442d18p-62;
	const bool is_negative = (x.to_bits() & traits::sign_mask) != 0;
	const typename traits::intermediate_type signed_distance(is_negative ? -distance : distance);
	return {uint32_t(is_negative ? 0 - nearest_quadrant : nearest_quadrant), signed_distance * half_pi_per_unit};
}

/// Calls function(distance, quadrant) with the reduced angle. The result is a NaN for an infinite x and for a NaN
template <typename fp, typename Function>
[[nodiscard]] constexpr fp apply_to_reduced_angle(fp x, Function function) noexcept {
	using traits = fp_traits<fp>;
	const uint32_t magnitude = x.to_bits() & ~traits::sign_mask;
	// A call of its own, so that the compiler can simplify the function for quadrant 0
	if (magnitude <= max_unreduced_magnitude)
		return function(typename traits::intermediate_type(x.to_float()), 0);
	if (magnitude >= traits::exponent_mask) [[unlikely]]
		return x - x;
	const reduced_angle<fp> angle = magnitude < min_large_magnitude ? reduce_medium_angle(x) : reduce_large_angle(x);
	return function(angle.distance, angle.quadrant);
}
} // namespace det_float::detail
