// Project: det-float, File: src/det_float/math/fmod.hpp

// Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
// This file is licensed under The 3-Clause BSD License, with full text available in the LICENSE file.
// Contributors: Sherry Ignatchenko, Serhii Iliukhin, Bobula Dalma
#pragma once

#include <det_float/math/isfinite.hpp>
#include <det_float/math/isnan.hpp>
#include <det_float/traits.hpp>

#include <bit>
#include <cstdint>

namespace det_float {
template <typename fp>
[[nodiscard]] constexpr fp fmod(fp val, fp max) noexcept {
	using traits = fp_traits<fp>;
	if (traits::equal_to_zero(max) || isnan(max) || !isfinite(val))
		return (val * max) / (val * max);

	const uint32_t sign = val.to_bits() & traits::sign_mask;
	const uint32_t val_magnitude = val.to_bits() & ~traits::sign_mask;
	const uint32_t max_magnitude = max.to_bits() & ~traits::sign_mask;
	if (val_magnitude < max_magnitude)
		return val;

	constexpr uint32_t hidden_bit = traits::significand_mask + 1;
	struct parts {
		/// The highest set bit is hidden_bit, also for a subnormal number
		uint32_t significand;
		/// With the bias. 0 and below for a subnormal number
		int exponent;
	};
	const auto split = [](uint32_t magnitude) noexcept -> parts {
		if (magnitude >= hidden_bit)
			return {(magnitude & traits::significand_mask) | hidden_bit, int(magnitude >> traits::significant_bit_count)};
		const int shift = std::countl_zero(magnitude) - std::countl_zero(hidden_bit);
		return {magnitude << shift, 1 - shift};
	};
	auto [remainder, exponent] = split(val_magnitude);
	const auto [divisor, divisor_exponent] = split(max_magnitude);

	/* x mod y */
	for (; exponent > divisor_exponent; --exponent) {
		if (remainder >= divisor)
			remainder -= divisor;
		remainder <<= 1;
	}
	if (remainder >= divisor)
		remainder -= divisor;
	if (remainder == 0)
		return fp::from_bits(sign);

	const int shift = std::countl_zero(remainder) - std::countl_zero(hidden_bit);
	remainder <<= shift;
	exponent -= shift;
	if (exponent > 0)
		return fp::from_bits(sign | (uint32_t(exponent) << traits::significant_bit_count) | (remainder & traits::significand_mask));
	return fp::from_bits(sign | (remainder >> (1 - exponent)));
}
} // namespace det_float
