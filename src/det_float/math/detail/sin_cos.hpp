// Project: det-float, File: src/det_float/math/detail/sin_cos.hpp

// The coefficients come from __sindf.c and __cosdf.c in musl:
// ====================================================
// Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
//
// Developed at SunPro, a Sun Microsystems, Inc. business.
// Permission to use, copy, modify, and distribute this
// software is freely granted, provided that this notice
// is preserved.
// ====================================================

// Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
// This file is licensed under The 3-Clause BSD License, with full text available in the LICENSE file.
// Contributors: Sherry Ignatchenko, Serhii Iliukhin, Bobula Dalma

#pragma once

#include <det_float/traits.hpp>

#include <cstdint>

namespace det_float::detail {
/// 2^-12. Below it, x is the nearest float to sin(x) and tan(x). This also keeps the sign of -0
inline constexpr uint32_t min_kernel_magnitude = 0x3980'0000;

/// scale + scale*z * (c0 + c1*z + c2*z^2 + c3*z^3)
struct kernel_polynomial {
	double c0, c1, c2, c3;

	template <typename Intermediate>
	[[nodiscard]] constexpr Intermediate operator()(Intermediate scale, Intermediate z) const noexcept {
		return scale + scale * z * (z * c1 + c0 + z * z * (z * c3 + c2));
	}
};

/// sin(x) for the scale x and z = x^2
inline constexpr kernel_polynomial sin_polynomial = {-0x15555554cbac77.0p-55, 0x111110896efbb2.0p-59, -0x1a00f9e2cae774.0p-65, 0x16cd878c3b46a7.0p-71};
/// cos(x) for the scale 1 and z = x^2
inline constexpr kernel_polynomial cos_polynomial = {-0x1ffffffd0c5e81.0p-54, 0x155553e1053a42.0p-57, -0x16c087e80f1e27.0p-62, 0x199342e0ee5069.0p-68};
/// The index is the lowest bit of the quadrant
inline constexpr kernel_polynomial quadrant_polynomials[] = {sin_polynomial, cos_polynomial};

/// Negates value when the lowest bit of is_negative is set
template <typename fp>
[[nodiscard]] constexpr fp negate_if(fp value, uint32_t is_negative) noexcept {
	return fp::from_bits(value.to_bits() ^ (is_negative & 1) * fp_traits<fp>::sign_mask);
}

/// sin(quadrant * pi/2 + distance)
template <typename fp>
[[nodiscard]] constexpr fp sin_of_reduced_angle(typename fp_traits<fp>::intermediate_type distance, uint32_t quadrant) noexcept {
	// Array elements and no condition, because a CPU cannot predict the quadrant
	const uint32_t is_cos = quadrant & 1;
	const typename fp_traits<fp>::intermediate_type scales[] = {distance, 1.};
	const fp result = quadrant_polynomials[is_cos](scales[is_cos], distance * distance).to_float();
	return negate_if(result, quadrant >> 1);
}
} // namespace det_float::detail
