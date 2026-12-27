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

#include <det_float/math/atan.hpp>
#include <det_float/math/detail/utils.hpp>

namespace det_float {
template <typename fp>
struct __atan2_data {
	static constexpr fp pi = fp(float(3.1415927410e+00));     /* 0x40490fdb */
	static constexpr fp pi_lo = fp(float(-8.7422776573e-08)); /* 0xb3bbbd2e */
};

template <typename fp>
constexpr fp _atan2(fp y, fp x) {
	fp z;
	uint32_t m, ix, iy;

	if (fp_traits<fp>::isnan(x) ||
			fp_traits<fp>::isnan(y))
		return x + y;
	ix = fp_traits<fp>::bit_cast_to_ieee_uint32(x);
	iy = fp_traits<fp>::bit_cast_to_ieee_uint32(y);
	if (ix == 0x3f800000) /* x=1.0 */
		return atan(y);

	m = ((iy >> 31) & 1) | ((ix >> 30) & 2); /* 2*sign(x)+sign(y) */
	ix &= 0x7fffffff;
	iy &= 0x7fffffff;

	/* when y = 0 */
	if (iy == 0) {
		switch (m) {
		case 0:
		case 1: return y;                     /* atan(+-0,+anything)=+-0 */
		case 2: return __atan2_data<fp>::pi;  /* atan(+0,-anything) = pi */
		case 3: return -__atan2_data<fp>::pi; /* atan(-0,-anything) =-pi */
		}
	}
	/* when x = 0 */
	if (ix == 0)
		return m & 1 ? -__atan2_data<fp>::pi / fp(2.f) : __atan2_data<fp>::pi / fp(2.f);
	/* when x is INF */
	if (ix == 0x7f800000) {
		if (iy == 0x7f800000) {
			switch (m) {
			case 0: return __atan2_data<fp>::pi / fp(4.f);            /* atan(+INF,+INF) */
			case 1: return -__atan2_data<fp>::pi / fp(4.f);           /* atan(-INF,+INF) */
			case 2: return fp(3.f) * __atan2_data<fp>::pi / fp(4.f);  /*atan(+INF,-INF)*/
			case 3: return fp(-3.f) * __atan2_data<fp>::pi / fp(4.f); /*atan(-INF,-INF)*/
			}
		} else {
			switch (m) {
			case 0: return fp(0.0f);              /* atan(+...,+INF) */
			case 1: return fp(-0.0f);             /* atan(-...,+INF) */
			case 2: return __atan2_data<fp>::pi;  /* atan(+...,-INF) */
			case 3: return -__atan2_data<fp>::pi; /* atan(-...,-INF) */
			}
		}
	}
	/* |y/x| > 0x1p26 */
	if (ix + (26 << 23) < iy || iy == 0x7f800000)
		return m & 1 ? -__atan2_data<fp>::pi / fp(2.f) : __atan2_data<fp>::pi / fp(2.f);

	/* z = atan(|y/x|) with correct underflow */
	if ((m & 2) && iy + (26 << 23) < ix) /*|y/x| < 0x1p-26, x < 0 */
		z = 0.0;
	else
		z = atan(abs(y / x));
	switch (m) {
	case 0: return z;                                                     /* atan(+,+) */
	case 1: return -z;                                                    /* atan(-,+) */
	case 2: return __atan2_data<fp>::pi - (z - __atan2_data<fp>::pi_lo);  /* atan(+,-) */
	default: return (z - __atan2_data<fp>::pi_lo) - __atan2_data<fp>::pi; /* case 3: atan(-,-) */
	}
}

template <typename fp>
constexpr auto atan2(fp y, fp x) {
	return _atan2(fp_traits<fp>::to_fallback(y), fp_traits<fp>::to_fallback(x));
}
} // namespace det_float
