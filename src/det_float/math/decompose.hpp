// Project: det-float, File: src/det_float/math/decompose.hpp

// Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
// This file is licensed under The 3-Clause BSD License, with full text available in the LICENSE file.
// Contributors: Bobula Dalma

#pragma once

#include <det_float/detail/guidelines.hpp>
#include <det_float/math/signbit.hpp>
#include <det_float/traits.hpp>

#include <cstdint>

namespace det_float {
struct float_parts {
	int32_t mantissa;
	int32_t exponent;
};

/// The integers with value == mantissa * 2^exponent. Requires a finite value. The sign of -0 is lost.
/// The mantissa has 24 bits, or fewer when value is subnormal or 0. The exponent is then -149
template <typename fp>
[[nodiscard]] constexpr float_parts decompose(fp value) noexcept {
	using traits = fp_traits<fp>;
	const uint32_t magnitude = value.to_bits() & ~traits::sign_mask;
	DET_FLOAT_ASSUMERT(magnitude < traits::exponent_mask);

	const uint32_t biased_exponent = magnitude >> traits::significant_bit_count;
	const bool is_normal = biased_exponent != 0;
	const auto mantissa = int32_t((magnitude & traits::significand_mask) | uint32_t(is_normal) << traits::significant_bit_count);
	// The smallest normal exponent also applies to the subnormals
	const int32_t exponent = int32_t(is_normal ? biased_exponent : 1) - traits::exponent_bias - traits::significant_bit_count;
	return {signbit(value) ? -mantissa : mantissa, exponent};
}
} // namespace det_float
