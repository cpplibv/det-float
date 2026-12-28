// Project: det-float, File: src/det_float/math/floor.hpp

// Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
// This file is licensed under The 3-Clause BSD License, with full text available in the LICENSE file.
// Contributors: Sherry Ignatchenko, Serhii Iliukhin, Bobula Dalma

#pragma once

#include <det_float/math/signbit.hpp>
#include <det_float/traits.hpp>

#include <cstdint>

namespace det_float {
template <typename fp>
[[nodiscard]] constexpr fp floor(fp val) noexcept {
	int e = fp_traits<fp>::get_exp(val);
	uint32_t vali = val.to_bits();
	uint32_t m;

	if (e >= fp_traits<fp>::significant_bit_count)
		return val;
	if (e >= 0) {
		m = fp_traits<fp>::significand_mask >> e;
		if ((vali & m) == 0)
			return val;
		if (signbit(val))
			vali += m;
		vali &= ~m;
		val = fp::from_bits(vali);
	} else {
		if (!signbit(val))
			val = fp::from_bits(0);
		else if (!fp_traits<fp>::equal_to_zero(val))
			val = fp(-1.f);
	}
	return val;
}
} // namespace det_float
