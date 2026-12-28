// Project: det-float, File: src/det_float/math/log10.hpp

// ====================================================
// Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
//
// Developed at SunPro, a Sun Microsystems, Inc. business.
// Permission to use, copy, modify, and distribute this
// software is freely granted, provided that this notice
// is preserved.
// ====================================================

/*
 * See comments in log10.c.
 */
// Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
// This file is licensed under The 3-Clause BSD License, with full text available in the LICENSE file.
// Contributors: Sherry Ignatchenko, Serhii Iliukhin, Bobula Dalma, Császár Mátyás
#pragma once

#include <det_float/math/detail/utils.hpp>
#include <det_float/traits.hpp>

#include <cstdint>

namespace det_float::detail {
template <typename fp>
struct log10_data {
	static constexpr fp ivln10hi = fp(float(4.3432617188e-01));  /* 0x3ede6000 */
	static constexpr fp ivln10lo = fp(float(-3.1689971365e-05)); /* 0xb804ead9 */
	static constexpr fp log10_2hi = fp(float(3.0102920532e-01)); /* 0x3e9a2080 */
	static constexpr fp log10_2lo = fp(float(7.9034151668e-07)); /* 0x355427db */
	/* |(log(1+s)-log(1-s))/s - Lg(s)| < 2**-34.24 (~[-4.95e-11, 4.97e-11]). */
	static constexpr fp Lg1 = fp(float(0xaaaaaa.0p-24)); /* 0.66666662693 */
	static constexpr fp Lg2 = fp(float(0xccce13.0p-25)); /* 0.40000972152 */
	static constexpr fp Lg3 = fp(float(0x91e9ee.0p-25)); /* 0.28498786688 */
	static constexpr fp Lg4 = fp(float(0xf89e26.0p-26)); /* 0.24279078841 */
};
} // namespace det_float::detail

namespace det_float {
template <typename fp>
[[nodiscard]] constexpr fp log10(fp x) noexcept {
	using data = detail::log10_data<fp>;
	using traits = fp_traits<fp>;
	constexpr uint32_t quiet_nan_bits = 0x7fc0'0000;

	uint32_t bits = x.to_bits();
	int k = 0;
	if (traits::equal_to_zero(x))
		return fp(-1.f) / (x * x); // log(+-0)=-inf
	if (bits & traits::sign_mask)
		return fp::from_bits(quiet_nan_bits);
	if (bits >= traits::exponent_mask)
		return x;
	if (bits == detail::bits_of_float(1.f))
		return fp(0.f);
	if (bits < detail::bits_of_float(0x1p-126f)) { // Subnormal
		bits = (x * fp(0x1p25f)).to_bits();
		k = -25;
	}

	/* reduce x into [sqrt(2)/2, sqrt(2)] */
	constexpr uint32_t half_sqrt2 = detail::bits_of_float(0x1.6a09e6p-1f);
	bits += detail::bits_of_float(1.f) - half_sqrt2;
	k += int(bits >> traits::significant_bit_count) - traits::exponent_bias;
	const fp f = fp::from_bits((bits & traits::significand_mask) + half_sqrt2) - fp(1.f);

	const fp s = f / (fp(2.f) + f);
	const fp z = s * s;
	const fp w = z * z;
	const fp t1 = w * (data::Lg2 + w * data::Lg4);
	const fp t2 = z * (data::Lg1 + w * data::Lg3);
	const fp R = t2 + t1;
	const fp hfsq = fp(0.5f) * f * f;

	const fp hi = fp::from_bits((f - hfsq).to_bits() & detail::high_bits_mask);
	const fp lo = f - hi - hfsq + s * (hfsq + R);
	const fp dk = fp(float(k));
	return dk * data::log10_2lo + (lo + hi) * data::ivln10lo + lo * data::ivln10hi + hi * data::ivln10hi + dk * data::log10_2hi;
}
} // namespace det_float
