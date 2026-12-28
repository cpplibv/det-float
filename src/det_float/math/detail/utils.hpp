// Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
// This file is licensed under The 3-Clause BSD License, with full text available in the LICENSE file.
// Contributors: Sherry Ignatchenko, Serhii Iliukhin, Bobula Dalma
#pragma once

#include <det_float/traits.hpp>

#include <cstdint>

namespace det_float::detail {
template <typename fp>
[[nodiscard]] constexpr uint32_t top12(fp x) noexcept {
	return x.to_bits() >> 20;
}

template <typename fp>
[[nodiscard]] constexpr fp out_of_range_result(uint32_t sign, float y) noexcept {
	// TODO: musl multiplies the result by y, which gives infinity or 0
	return fp(sign ? -y : y);
}

template <typename fp>
[[nodiscard]] constexpr fp overflow_result(uint32_t sign) noexcept {
	return out_of_range_result<fp>(sign, 0x1p97f);
}

template <typename fp>
[[nodiscard]] constexpr fp underflow_result(uint32_t sign) noexcept {
	return out_of_range_result<fp>(sign, 0x1p-95f);
}

template <typename fp>
[[nodiscard]] constexpr fp divide_by_zero_result(uint32_t sign) noexcept {
	using traits = fp_traits<fp>;
	// From bits, because fast math makes the infinity of float undefined
	return fp::from_bits(sign * traits::sign_mask + traits::exponent_mask);
}
} // namespace det_float::detail
