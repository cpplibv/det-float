// Project: det-float, File: src/det_float/math/tan.hpp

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

#include <det_float/math/detail/angle_reduction.hpp>
#include <det_float/math/detail/sin_cos.hpp>
#include <det_float/math/detail/utils.hpp>
#include <det_float/traits.hpp>

#include <cstdint>

namespace det_float {
template <typename fp>
[[nodiscard]] constexpr fp tan(fp x) noexcept {
	if ((x.to_bits() & ~fp_traits<fp>::sign_mask) < detail::min_kernel_magnitude)
		return x;
	return detail::apply_to_reduced_angle(x, [](auto distance, uint32_t quadrant) noexcept {
		using intermediate = decltype(distance);
		const intermediate z = distance * distance;
		const intermediate parts[] = {detail::sin_polynomial(distance, z), detail::cos_polynomial(intermediate(1.), z)};

		// tan(x + pi/2) = -1/tan(x). Array elements for the same reason as in sin_of_reduced_angle
		const uint32_t is_inverse = quadrant & 1;
		const fp ratio = (parts[is_inverse] / parts[is_inverse ^ 1]).to_float();
		return detail::negate_if(ratio, is_inverse);
	});
}
} // namespace det_float
