// Project: det-float, File: src/det_float/math/sin.hpp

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
#include <det_float/traits.hpp>

#include <cstdint>

namespace det_float {
template <typename fp>
[[nodiscard]] constexpr fp sin(fp x) noexcept {
	if ((x.to_bits() & ~fp_traits<fp>::sign_mask) < detail::min_kernel_magnitude)
		return x;
	return detail::apply_to_reduced_angle(x, [](auto distance, uint32_t quadrant) noexcept {
		return detail::sin_of_reduced_angle<fp>(distance, quadrant);
	});
}
} // namespace det_float
