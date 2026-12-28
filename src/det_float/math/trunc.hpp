// Project: det-float, File: src/det_float/math/trunc.hpp

// Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
// This file is licensed under The 3-Clause BSD License, with full text available in the LICENSE file.
// Contributors: Sherry Ignatchenko, Serhii Iliukhin, Bobula Dalma

#pragma once

#include <det_float/traits.hpp>

#include <cstdint>

namespace det_float {
template <typename fp>
[[nodiscard]] constexpr fp trunc(fp val) noexcept {
	int e = fp_traits<fp>::get_exp(val) + 9;
	uint32_t vali = val.to_bits();
	uint32_t m;

	if (e >= 23 + 9)
		return val;
	if (e < 9)
		e = 1;
	m = 0xffffffff >> e;
	if ((vali & m) == 0)
		return val;
	vali &= ~m;
	return fp::from_bits(vali);
}
} // namespace det_float
