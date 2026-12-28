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
#include <det_float/math/isnan.hpp>

#include <cstdint>

namespace det_float::detail {
template <typename fp>
struct atan2_data {
	static constexpr fp pi = fp(float(3.1415927410e+00));     /* 0x40490fdb */
	static constexpr fp pi_lo = fp(float(-8.7422776573e-08)); /* 0xb3bbbd2e */
};
} // namespace det_float::detail

namespace det_float {
template <typename fp>
[[nodiscard]] constexpr fp atan2(fp y, fp x) noexcept {
	fp z;
	uint32_t m, ix, iy;

	if (isnan(x) ||
			isnan(y))
		return x + y;
	ix = x.to_bits();
	iy = y.to_bits();
	if (ix == 0x3f800000) /* x=1.0 */
		return atan(y);

	m = ((iy >> 31) & 1) | ((ix >> 30) & 2); /* 2*sign(x)+sign(y) */
	ix &= 0x7fffffff;
	iy &= 0x7fffffff;

	/* when y = 0 */
	if (iy == 0) {
		switch (m) {
		case 0:
		case 1: return y;                           /* atan(+-0,+anything)=+-0 */
		case 2: return detail::atan2_data<fp>::pi;  /* atan(+0,-anything) = pi */
		case 3: return -detail::atan2_data<fp>::pi; /* atan(-0,-anything) =-pi */
		}
	}
	/* when x = 0 */
	if (ix == 0)
		return m & 1 ? -detail::atan2_data<fp>::pi / fp(2.f) : detail::atan2_data<fp>::pi / fp(2.f);
	/* when x is INF */
	if (ix == 0x7f800000) {
		if (iy == 0x7f800000) {
			switch (m) {
			case 0: return detail::atan2_data<fp>::pi / fp(4.f);            /* atan(+INF,+INF) */
			case 1: return -detail::atan2_data<fp>::pi / fp(4.f);           /* atan(-INF,+INF) */
			case 2: return fp(3.f) * detail::atan2_data<fp>::pi / fp(4.f);  /*atan(+INF,-INF)*/
			case 3: return fp(-3.f) * detail::atan2_data<fp>::pi / fp(4.f); /*atan(-INF,-INF)*/
			}
		} else {
			switch (m) {
			case 0: return fp(0.0f);                    /* atan(+...,+INF) */
			case 1: return fp(-0.0f);                   /* atan(-...,+INF) */
			case 2: return detail::atan2_data<fp>::pi;  /* atan(+...,-INF) */
			case 3: return -detail::atan2_data<fp>::pi; /* atan(-...,-INF) */
			}
		}
	}
	/* |y/x| > 0x1p26 */
	if (ix + (26 << 23) < iy || iy == 0x7f800000)
		return m & 1 ? -detail::atan2_data<fp>::pi / fp(2.f) : detail::atan2_data<fp>::pi / fp(2.f);

	/* z = atan(|y/x|) with correct underflow */
	if ((m & 2) && iy + (26 << 23) < ix) /*|y/x| < 0x1p-26, x < 0 */
		z = fp(0.f);
	else
		z = atan(abs(y / x));
	switch (m) {
	case 0: return z;                                                                 /* atan(+,+) */
	case 1: return -z;                                                                /* atan(-,+) */
	case 2: return detail::atan2_data<fp>::pi - (z - detail::atan2_data<fp>::pi_lo);  /* atan(+,-) */
	default: return (z - detail::atan2_data<fp>::pi_lo) - detail::atan2_data<fp>::pi; /* case 3: atan(-,-) */
	}
}
} // namespace det_float
