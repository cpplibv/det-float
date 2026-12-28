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
#include <det_float/math/detail/asin_acos.hpp>
#include <det_float/math/detail/utils.hpp>
#include <det_float/math/sqrt.hpp>
#include <det_float/traits.hpp>

#include <cstdint>

namespace det_float {
template <typename fp>
[[nodiscard]] constexpr fp asin(fp x) noexcept {
	constexpr fp half_pi = fp(float(1.570796326794896558e+00));

	const uint32_t bits = x.to_bits();
	const uint32_t magnitude = bits & ~fp_traits<fp>::sign_mask;

	if (magnitude >= detail::bits_of_float(1.f)) {
		if (magnitude == detail::bits_of_float(1.f))
			return x * half_pi;
		return fp(0.f) / (x - x); // No result, or a NaN
	}
	if (magnitude < detail::bits_of_float(0.5f)) {
		if (magnitude < detail::bits_of_float(0x1p-12f))
			return x;
		return x + x * detail::asin_correction(x * x);
	}
	const fp z = (fp(1.f) - abs(x)) * fp(0.5f);
	const fp s = sqrt(z);
	x = half_pi - fp(2.f) * (s + s * detail::asin_correction(z));
	if (bits != magnitude)
		return -x;
	return x;
}
} // namespace det_float
