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

#include <det_float/math/detail/utils.hpp>

namespace det_float::detail {
template <typename fp>
constexpr fp __sindf(fp x /*must_be_double*/) {
	fp r, s, w, z; // must_be_double

	fp S1 = fp(float(-0x15555554cbac77.0p-55)); /* -0.166666666416265235595 */    // must_be_double
	fp S2 = fp(float(0x111110896efbb2.0p-59)); /*  0.0083333293858894631756 */    // must_be_double
	fp S3 = fp(float(-0x1a00f9e2cae774.0p-65)); /* -0.000198393348360966317347 */ // must_be_double
	fp S4 = fp(float(0x16cd878c3b46a7.0p-71)); /*  0.0000027183114939898219064 */ // must_be_double

	/* Try to optimize for parallel evaluation as in __tandf.c. */
	z = x * x;
	w = z * z;
	r = S3 + z * S4;
	s = z * x;
	return (x + s * (S1 + z * S2)) + s * w * r;
}
} // namespace det_float::detail
