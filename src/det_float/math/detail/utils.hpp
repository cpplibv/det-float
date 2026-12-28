// Project: det-float, File: src/det_float/math/detail/utils.hpp

// Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
// This file is licensed under The 3-Clause BSD License, with full text available in the LICENSE file.
// Contributors: Sherry Ignatchenko, Serhii Iliukhin, Bobula Dalma
#pragma once

#include <det_float/traits.hpp>

#include <bit>
#include <cstdint>

namespace det_float::detail {
/// Keeps the high bits of a float. The square of the result, and its product with a similar number, are exact
inline constexpr uint32_t high_bits_mask = 0xffff'f000;

/// Names a bit pattern by its value. The bits of positive floats have the order of their values
[[nodiscard]] consteval uint32_t bits_of_float(float value) noexcept {
	return std::bit_cast<uint32_t>(value);
}

/// Negates value when the lowest bit of is_negative is set. No condition, because a CPU cannot predict random signs
template <typename fp>
[[nodiscard]] constexpr fp negate_if(fp value, uint32_t is_negative) noexcept {
	return fp::from_bits(value.to_bits() ^ (is_negative & 1) * fp_traits<fp>::sign_mask);
}

template <typename fp>
[[nodiscard]] constexpr fp divide_by_zero_result(uint32_t sign) noexcept {
	using traits = fp_traits<fp>;
	// From bits, because fast math makes the infinity of float undefined
	return fp::from_bits(sign * traits::sign_mask + traits::exponent_mask);
}
} // namespace det_float::detail
