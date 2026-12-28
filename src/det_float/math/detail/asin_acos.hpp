// Project: det-float, File: src/det_float/math/detail/asin_acos.hpp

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

namespace det_float::detail {
/// (asin(x) - x) / x for z = x^2, up to z = 0.25
template <typename fp>
[[nodiscard]] constexpr fp asin_correction(fp z) noexcept {
	constexpr fp p0 = fp(float(1.6666586697e-01));
	constexpr fp p1 = fp(float(-4.2743422091e-02));
	constexpr fp p2 = fp(float(-8.6563630030e-03));
	constexpr fp q1 = fp(float(-7.0662963390e-01));

	return z * (p0 + z * (p1 + z * p2)) / (fp(1.f) + z * q1);
}
} // namespace det_float::detail
