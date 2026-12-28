// Project: det-float, File: src/det_float/math/atan.hpp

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
#include <det_float/math/isnan.hpp>

#include <cstdint>

namespace det_float::detail {
template <typename fp>
struct atan_data {
	static constexpr fp atanhi[] = {
			fp(float(4.6364760399e-01)), /* atan(0.5)hi 0x3eed6338 */
			fp(float(7.8539812565e-01)), /* atan(1.0)hi 0x3f490fda */
			fp(float(9.8279368877e-01)), /* atan(1.5)hi 0x3f7b985e */
			fp(float(1.5707962513e+00)), /* atan(inf)hi 0x3fc90fda */
	};

	static constexpr fp atanlo[] = {
			fp(float(5.0121582440e-09)), /* atan(0.5)lo 0x31ac3769 */
			fp(float(3.7748947079e-08)), /* atan(1.0)lo 0x33222168 */
			fp(float(3.4473217170e-08)), /* atan(1.5)lo 0x33140fb4 */
			fp(float(7.5497894159e-08)), /* atan(inf)lo 0x33a22168 */
	};

	static constexpr fp aT[] = {
			fp(float(3.3333328366e-01)),
			fp(float(-1.9999158382e-01)),
			fp(float(1.4253635705e-01)),
			fp(float(-1.0648017377e-01)),
			fp(float(6.1687607318e-02)),
	};
};
} // namespace det_float::detail

namespace det_float {
template <typename fp>
[[nodiscard]] constexpr fp atan(fp x) noexcept {
	fp w, s1, s2, z;
	uint32_t ix, sign;
	int id;

	ix = x.to_bits();
	sign = ix >> 31;
	ix &= 0x7fffffff;
	if (ix >= 0x4c800000) { /* if |x| >= 2**26 */
		if (isnan(x))
			return x;
		z = detail::atan_data<fp>::atanhi[3] + fp(0x1p-120f);
		return sign ? -z : z;
	}
	if (ix < 0x3ee00000) {   /* |x| < 0.4375 */
		if (ix < 0x39800000) /* |x| < 2**-12 */
			return x;
		id = -1;
	} else {
		x = abs(x);
		if (ix < 0x3f980000) {     /* |x| < 1.1875 */
			if (ix < 0x3f300000) { /*  7/16 <= |x| < 11/16 */
				id = 0;
				x = (fp(2.f) * x - fp(1.f)) / (fp(2.f) + x);
			} else { /* 11/16 <= |x| < 19/16 */
				id = 1;
				x = (x - fp(1.0f)) / (x + fp(1.0f));
			}
		} else if (ix < 0x401c0000) { /* |x| < 2.4375 */
			id = 2;
			x = (x - fp(1.5f)) / (fp(1.0f) + fp(1.5f) * x);
		} else { /* 2.4375 <= |x| < 2**26 */
			id = 3;
			x = fp(-1.0f) / x;
		}
	}
	/* end of argument reduction */
	z = x * x;
	w = z * z;
	/* break sum from i=0 to 10 aT[i]z**(i+1) into odd and even poly */
	s1 = z * (detail::atan_data<fp>::aT[0] + w * (detail::atan_data<fp>::aT[2] + w * detail::atan_data<fp>::aT[4]));
	s2 = w * (detail::atan_data<fp>::aT[1] + w * detail::atan_data<fp>::aT[3]);
	if (id < 0)
		return x - x * (s1 + s2);
	z = detail::atan_data<fp>::atanhi[id] - ((x * (s1 + s2) - detail::atan_data<fp>::atanlo[id]) - x);
	return sign ? -z : z;
}
} // namespace det_float
