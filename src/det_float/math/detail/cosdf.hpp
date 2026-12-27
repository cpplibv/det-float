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
constexpr fp __cosdf(fp x /*must_be_double*/) {
	fp C0 = fp(float(-0x1ffffffd0c5e81.0p-54)); /* -0.499999997251031003120 */    // must_be_double
	fp C1 = fp(float(0x155553e1053a42.0p-57)); /*  0.0416666233237390631894 */    // must_be_double
	fp C2 = fp(float(-0x16c087e80f1e27.0p-62)); /* -0.00138867637746099294692 */  // must_be_double
	fp C3 = fp(float(0x199342e0ee5069.0p-68)); /*  0.0000243904487962774090654 */ // must_be_double

	fp r, w, z; // must_be_double

	/* Try to optimize for parallel evaluation as in __tandf.c. */
	z = x * x;
	w = z * z;
	r = C2 + z * C3;
	return ((fp(1.0) + z * C0) + w * C1) + (w * z) * r;
}
} // namespace det_float::detail
