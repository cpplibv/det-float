// Project: det-float, File: src/det_float/math/asin.hpp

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
#include <det_float/math/sqrt.hpp>

#include <cstdint>

namespace det_float::detail {
template <typename fp>
struct asin_data {
	static constexpr fp pio2 = fp(float(1.570796326794896558e+00)); // must_be_double

	static constexpr fp pS0 = fp(float(1.6666586697e-01));
	static constexpr fp pS1 = fp(float(-4.2743422091e-02));
	static constexpr fp pS2 = fp(float(-8.6563630030e-03));
	static constexpr fp qS1 = fp(float(-7.0662963390e-01));

	[[nodiscard]] static constexpr fp R(fp z) noexcept {
		fp p = z * (pS0 + z * (pS1 + z * pS2));
		fp q = fp(1.0f) + z * qS1;
		return p / q;
	}
};
} // namespace det_float::detail

namespace det_float {
template <typename fp>
[[nodiscard]] constexpr fp asin(fp x) noexcept {
	fp s; // must_be_double

	uint32_t hx = x.to_bits();
	uint32_t ix = hx & 0x7fffffff;
	/* |x| >= 1 */
	if (ix >= 0x3f800000) {
		/* |x| == 1 */
		if (ix == 0x3f800000)
			return x * detail::asin_data<fp>::pio2 + fp(0x1p-120f); /* asin(+-1) = +-pi/2 with inexact */
		return fp(0.f) / (x - x);                                   /* asin(|x|>1) is NaN */
	}
	if (ix < 0x3f000000) { /* |x| < 0.5 */
		/* if 0x1p-126 <= |x| < 0x1p-12, avoid raising underflow */
		if (ix < 0x39800000 && ix >= 0x00800000)
			return x;
		return x + x * detail::asin_data<fp>::R(x * x);
	}
	/* 1 > |x| >= 0.5 */
	fp z = (fp(1.f) - abs(x)) * fp(0.5f);
	s = sqrt(z);
	x = detail::asin_data<fp>::pio2 - fp(2.f) * (s + s * detail::asin_data<fp>::R(z));
	if (hx >> 31)
		return -x;
	return x;
}
} // namespace det_float
