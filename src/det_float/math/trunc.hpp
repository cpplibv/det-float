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
	using traits = fp_traits<fp>;
	const int exponent = traits::get_exp(val);
	if (exponent >= traits::significant_bit_count)
		return val;
	const uint32_t fraction_mask = exponent < 0 ? ~traits::sign_mask : traits::significand_mask >> exponent;
	return fp::from_bits(val.to_bits() & ~fraction_mask);
}
} // namespace det_float
