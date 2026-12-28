// Project: det-float, File: src/det_float/math/acos.hpp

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
// Contributors: Sherry Ignatchenko, Serhii Iliukhin, Bobula Dalma, Császár Mátyás
#pragma once

#include <det_float/math/sqrt.hpp>

#include <cstdint>

namespace det_float::detail {

template <typename fp>
struct acos_data {
	static constexpr fp pio2_hi = fp(float(1.5707962513e+00)); /* 0x3fc90fda */
	static constexpr fp pio2_lo = fp(float(7.5497894159e-08)); /* 0x33a22168 */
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
[[nodiscard]] constexpr fp acos(fp x) noexcept {
	fp z, w, s, c, df;
	uint32_t hx = x.to_bits();
	uint32_t ix;

	ix = hx & 0x7fffffff;
	/* |x| >= 1 or nan */
	if (ix >= 0x3f800000) {
		if (ix == 0x3f800000) {
			if (hx >> 31)
				return fp(2.f) * detail::acos_data<fp>::pio2_hi + fp(0x1p-120f);
			return fp(0.f);
		}
		return fp(0.f) / (x - x);
	}
	/* |x| < 0.5 */
	if (ix < 0x3f000000) {
		if (ix <= 0x32800000) /* |x| < 2**-26 */
			return detail::acos_data<fp>::pio2_hi + fp(0x1p-120f);
		return detail::acos_data<fp>::pio2_hi - (x - (detail::acos_data<fp>::pio2_lo - x * detail::acos_data<fp>::R(x * x)));
	}
	/* x < -0.5 */
	if (hx >> 31) {
		z = (fp(1.f) + x) * fp(0.5f);
		s = sqrt(z);
		w = detail::acos_data<fp>::R(z) * s - detail::acos_data<fp>::pio2_lo;
		return fp(2.f) * (detail::acos_data<fp>::pio2_hi - (s + w));
	}
	/* x > 0.5 */
	z = (fp(1.f) - x) * fp(0.5f);
	s = sqrt(z);
	hx = s.to_bits();
	df = fp::from_bits(hx & 0xfffff000);
	c = (z - df * df) / (s + df);
	w = detail::acos_data<fp>::R(z) * s + c;
	return fp(2.f) * (df + w);
}
} // namespace det_float
