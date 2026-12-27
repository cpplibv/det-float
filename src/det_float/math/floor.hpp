// Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
// This file is licensed under The 3-Clause BSD License, with full text available in the LICENSE file.
// Contributors: Sherry Ignatchenko, Serhii Iliukhin, Bobula Dalma

#pragma once

#include <det_float/math/detail/utils.hpp>

namespace det_float {
template <typename fp>
constexpr fp _floor(fp val) {
	int e = fp_traits<fp>::get_exp(val);
	uint32_t vali = fp_traits<fp>::bit_cast_to_ieee_uint32(val);
	uint32_t m;

	if (e >= fp_traits<fp>::significant_bit_count)
		return val;
	if (e >= 0) {
		m = fp_traits<fp>::significand_mask >> e;
		if ((vali & m) == 0)
			return val;
		if (fp_traits<fp>::get_sign(val))
			vali += m;
		vali &= ~m;
		val = fp_traits<fp>::bit_cast_from_ieee_uint32(vali);
	} else {
		if (!fp_traits<fp>::get_sign(val))
			val = fp_traits<fp>::bit_cast_from_ieee_uint32(0);
		else if (!fp_traits<fp>::equal_to_zero(val))
			val = fp(-1.f);
	}
	return val;
}

template <typename fp>
constexpr auto floor(fp val) {
	return _floor(fp_traits<fp>::to_fallback(val));
}
} // namespace det_float
