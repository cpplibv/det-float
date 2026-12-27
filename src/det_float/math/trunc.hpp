// Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
// This file is licensed under The 3-Clause BSD License, with full text available in the LICENSE file.
// Contributors: Sherry Ignatchenko, Serhii Iliukhin, Bobula Dalma

#pragma once

#include <det_float/math/detail/utils.hpp>

namespace det_float {
template <typename fp>
constexpr fp _trunc(fp val) {
	int e = fp_traits<fp>::get_exp(val) + 9;
	uint32_t vali = fp_traits<fp>::bit_cast_to_ieee_uint32(val);
	uint32_t m;

	if (e >= 23 + 9)
		return val;
	if (e < 9)
		e = 1;
	m = 0xffffffff >> e;
	if ((vali & m) == 0)
		return val;
	vali &= ~m;
	return fp_traits<fp>::bit_cast_from_ieee_uint32(vali);
}

template <typename fp>
constexpr auto trunc(fp val) {
	return _trunc(fp_traits<fp>::to_fallback(val));
}
} // namespace det_float
