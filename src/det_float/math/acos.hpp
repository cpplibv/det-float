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

#include <det_float/math/detail/asin_acos.hpp>
#include <det_float/math/detail/utils.hpp>
#include <det_float/math/sqrt.hpp>
#include <det_float/traits.hpp>

#include <cstdint>

namespace det_float {
template <typename fp>
[[nodiscard]] constexpr fp acos(fp x) noexcept {
	constexpr fp half_pi_head = fp(float(1.5707962513e+00)); // 0x3fc90fda
	constexpr fp half_pi_tail = fp(float(7.5497894159e-08)); // 0x33a22168

	const uint32_t bits = x.to_bits();
	const uint32_t magnitude = bits & ~fp_traits<fp>::sign_mask;
	const bool is_negative = bits != magnitude;

	if (magnitude >= detail::bits_of_float(1.f)) {
		if (magnitude > detail::bits_of_float(1.f)) // No result, or a NaN
			return fp(0.f) / (x - x);
		if (is_negative)
			return fp(2.f) * half_pi_head;
		return fp(0.f);
	}
	if (magnitude < detail::bits_of_float(0.5f)) {
		if (magnitude <= detail::bits_of_float(0x1p-26f))
			return half_pi_head;
		return half_pi_head - (x - (half_pi_tail - x * detail::asin_correction(x * x)));
	}
	if (is_negative) {
		const fp z = (fp(1.f) + x) * fp(0.5f);
		const fp s = sqrt(z);
		const fp w = detail::asin_correction(z) * s - half_pi_tail;
		return fp(2.f) * (half_pi_head - (s + w));
	}
	const fp z = (fp(1.f) - x) * fp(0.5f);
	const fp s = sqrt(z);
	const fp head = fp::from_bits(s.to_bits() & detail::high_bits_mask);
	const fp tail = (z - head * head) / (s + head);
	const fp w = detail::asin_correction(z) * s + tail;
	return fp(2.f) * (head + w);
}
} // namespace det_float
