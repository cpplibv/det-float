// Project: det-float, File: src/det_float/math/fmod.hpp

// Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
// This file is licensed under The 3-Clause BSD License, with full text available in the LICENSE file.
// Contributors: Sherry Ignatchenko, Serhii Iliukhin, Bobula Dalma
#pragma once

#include <det_float/math/isfinite.hpp>
#include <det_float/math/isnan.hpp>
#include <det_float/math/signbit.hpp>
#include <det_float/traits.hpp>

#include <cstdint>

namespace det_float {
template <typename fp>
[[nodiscard]] constexpr fp fmod(fp val, fp max) noexcept {
	int eval = fp_traits<fp>::get_exp(val) + 0x7f;
	int emax = fp_traits<fp>::get_exp(max) + 0x7f;
	uint32_t sval = signbit(val);
	uint32_t i;
	uint32_t vali = val.to_bits();
	uint32_t maxi = max.to_bits();

	if (fp_traits<fp>::equal_to_zero(max) ||
			isnan(max) ||
			!isfinite(val))
		return (val * max) / (val * max);
	if (vali << 1 <= maxi << 1) {
		if (vali << 1 == maxi << 1)
			return fp(0.f) * val;
		return val;
	}

	/* normalize x and y */
	if (!eval) {
		for (i = vali << 9; i >> 31 == 0; eval--, i <<= 1)
			;
		vali <<= -eval + 1;
	} else {
		vali &= 0xffffffff >> 9;
		vali |= 1U << 23;
	}
	if (!emax) {
		for (i = maxi << 9; i >> 31 == 0; emax--, i <<= 1)
			;
		maxi <<= -emax + 1;
	} else {
		maxi &= 0xffffffff >> 9;
		maxi |= 1U << 23;
	}

	/* x mod y */
	for (; eval > emax; eval--) {
		i = vali - maxi;
		if (i >> 31 == 0) {
			if (i == 0)
				return fp(0.f) * val;
			vali = i;
		}
		vali <<= 1;
	}
	i = vali - maxi;
	if (i >> 31 == 0) {
		if (i == 0)
			return fp(0.f) * val;
		vali = i;
	}
	for (; vali >> 23 == 0; vali <<= 1, eval--)
		;

	/* scale result up */
	if (eval > 0) {
		vali -= 1U << 23;
		vali |= uint32_t(eval) << 23;
	} else {
		vali >>= -eval + 1;
	}
	val = fp::from_bits(vali);
	return sval ? -val : val;
}
} // namespace det_float
