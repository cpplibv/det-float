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
	using traits = fp_traits<fp>;
	const int exponent = traits::get_exp(val);
	if (exponent >= traits::significant_bit_count)
		return val;
	if (exponent < 0) {
		if (!signbit(val))
			return fp(0.f);
		return traits::equal_to_zero(val) ? val : fp(-1.f);
	}

	const uint32_t fraction_mask = traits::significand_mask >> exponent;
	uint32_t bits = val.to_bits();
	if ((bits & fraction_mask) == 0)
		return val;
	if (signbit(val))
		bits += fraction_mask;
	return fp::from_bits(bits & ~fraction_mask);
}
} // namespace det_float
