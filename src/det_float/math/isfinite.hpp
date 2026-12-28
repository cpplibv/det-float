// Project: det-float, File: src/det_float/math/isfinite.hpp

// Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
// This file is licensed under The 3-Clause BSD License, with full text available in the LICENSE file.
// Contributors: Sherry Ignatchenko, Serhii Iliukhin, Bobula Dalma, Császár Mátyás, Victor Istomin
#pragma once

#include <det_float/traits.hpp>

namespace det_float {
template <typename fp>
[[nodiscard]] constexpr bool isfinite(fp val) noexcept {
	return (val.to_bits() & ~fp_traits<fp>::sign_mask) < fp_traits<fp>::exponent_mask;
}
} // namespace det_float
