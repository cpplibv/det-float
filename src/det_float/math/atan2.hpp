// Project: det-float, File: src/det_float/math/atan2.hpp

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

#include <det_float/math/abs.hpp>
#include <det_float/math/atan.hpp>
#include <det_float/math/detail/utils.hpp>
#include <det_float/math/isnan.hpp>
#include <det_float/traits.hpp>

#include <cstdint>

namespace det_float {
template <typename fp>
[[nodiscard]] constexpr fp atan2(fp y, fp x) noexcept {
	using traits = fp_traits<fp>;
	constexpr fp pi = fp(float(3.1415927410e+00));       // 0x40490fdb
	constexpr fp pi_tail = fp(float(-8.7422776573e-08)); // 0xb3bbbd2e

	if (isnan(x) || isnan(y))
		return x + y;
	const uint32_t x_bits = x.to_bits();
	const uint32_t y_bits = y.to_bits();
	if (x_bits == detail::bits_of_float(1.f))
		return atan(y);

	const uint32_t signs = (y_bits >> 31) | ((x_bits >> 30) & 2); // 2*sign(x)+sign(y)
	const uint32_t x_magnitude = x_bits & ~traits::sign_mask;
	const uint32_t y_magnitude = y_bits & ~traits::sign_mask;

	if (y_magnitude == 0) {
		switch (signs) {
		case 0:
		case 1: return y;    // atan(+-0,+anything)=+-0
		case 2: return pi;   // atan(+0,-anything) = pi
		default: return -pi; // atan(-0,-anything) =-pi
		}
	}
	if (x_magnitude == traits::exponent_mask) {
		if (y_magnitude == traits::exponent_mask) {
			switch (signs) {
			case 0: return pi / fp(4.f);             // atan(+INF,+INF)
			case 1: return -pi / fp(4.f);            // atan(-INF,+INF)
			case 2: return fp(3.f) * pi / fp(4.f);   // atan(+INF,-INF)
			default: return fp(-3.f) * pi / fp(4.f); // atan(-INF,-INF)
			}
		}
		switch (signs) {
		case 0: return fp(0.f);  // atan(+...,+INF)
		case 1: return fp(-0.f); // atan(-...,+INF)
		case 2: return pi;       // atan(+...,-INF)
		default: return -pi;     // atan(-...,-INF)
		}
	}
	/// 2^26 as a difference of two exponents
	constexpr uint32_t max_ratio = 26 << traits::significant_bit_count;
	if (x_magnitude == 0 || x_magnitude + max_ratio < y_magnitude || y_magnitude == traits::exponent_mask)
		return signs & 1 ? -pi / fp(2.f) : pi / fp(2.f);

	fp z = fp(0.f); // The result for a tiny |y/x| and x < 0, where the quotient could underflow
	if (!(signs & 2) || y_magnitude + max_ratio >= x_magnitude)
		z = atan(abs(y / x));
	switch (signs) {
	case 0: return z;                   // atan(+,+)
	case 1: return -z;                  // atan(-,+)
	case 2: return pi - (z - pi_tail);  // atan(+,-)
	default: return (z - pi_tail) - pi; // atan(-,-)
	}
}
} // namespace det_float
