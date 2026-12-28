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
#include <det_float/math/detail/utils.hpp>
#include <det_float/math/isnan.hpp>
#include <det_float/traits.hpp>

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
	using data = detail::atan_data<fp>;
	const uint32_t bits = x.to_bits();
	const uint32_t magnitude = bits & ~fp_traits<fp>::sign_mask;
	const uint32_t is_negative = bits >> 31;

	if (magnitude >= detail::bits_of_float(0x1p26f)) {
		if (isnan(x))
			return x;
		return detail::negate_if(data::atanhi[3], is_negative);
	}

	/// The element of the tables, -1 when x needs no reduction
	int index = -1;
	if (magnitude < detail::bits_of_float(0.4375f)) {
		if (magnitude < detail::bits_of_float(0x1p-12f))
			return x;
	} else {
		x = abs(x);
		// Not one chain of conditions on purpose: large inputs would take more branches
		if (magnitude < detail::bits_of_float(1.1875f)) {
			if (magnitude < detail::bits_of_float(0.6875f)) {
				index = 0;
				x = (fp(2.f) * x - fp(1.f)) / (fp(2.f) + x);
			} else {
				index = 1;
				x = (x - fp(1.f)) / (x + fp(1.f));
			}
		} else if (magnitude < detail::bits_of_float(2.4375f)) {
			index = 2;
			x = (x - fp(1.5f)) / (fp(1.f) + fp(1.5f) * x);
		} else {
			index = 3;
			x = fp(-1.f) / x;
		}
	}

	const fp z = x * x;
	const fp w = z * z;
	/* break sum from i=0 to 10 aT[i]z**(i+1) into odd and even poly */
	const fp s1 = z * (data::aT[0] + w * (data::aT[2] + w * data::aT[4]));
	const fp s2 = w * (data::aT[1] + w * data::aT[3]);
	if (index < 0)
		return x - x * (s1 + s2);
	return detail::negate_if(data::atanhi[index] - ((x * (s1 + s2) - data::atanlo[index]) - x), is_negative);
}
} // namespace det_float
