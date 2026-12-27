// Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
// This file is licensed under The 3-Clause BSD License, with full text available in the LICENSE file.
// Contributors: Sherry Ignatchenko, Serhii Iliukhin, Bobula Dalma

#pragma once

#include <det_float/math/detail/utils.hpp>

namespace det_float {
template <typename fp>
constexpr fp max(fp a, fp b) {
	if (fp_traits<fp>::isnan(a))
		return b;
	if (fp_traits<fp>::isnan(b))
		return a;
	if (fp_traits<fp>::get_sign(a) != fp_traits<fp>::get_sign(b))
		return fp_traits<fp>::get_sign(a) ? b : a;
	return a < b ? b : a;
}
} // namespace det_float
