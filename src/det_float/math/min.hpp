// Project: det-float, File: src/det_float/math/min.hpp

// Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
// This file is licensed under The 3-Clause BSD License, with full text available in the LICENSE file.
// Contributors: Sherry Ignatchenko, Serhii Iliukhin, Bobula Dalma

#pragma once

#include <det_float/math/isnan.hpp>
#include <det_float/math/signbit.hpp>

namespace det_float {
template <typename fp>
[[nodiscard]] constexpr fp min(fp a, fp b) noexcept {
	if (isnan(a))
		return b;
	if (isnan(b))
		return a;
	if (signbit(a) != signbit(b))
		return signbit(a) ? a : b;
	return a < b ? a : b;
}
} // namespace det_float
