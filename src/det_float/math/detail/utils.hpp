// Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
// This file is licensed under The 3-Clause BSD License, with full text available in the LICENSE file.
// Contributors: Sherry Ignatchenko, Serhii Iliukhin, Bobula Dalma
#pragma once

#include <det_float/traits.hpp>

#include <cstdint>
#include <limits>
#include <numbers>

namespace det_float::detail {
constexpr double PI2 = std::numbers::pi / 2;

template <typename fp>
constexpr uint32_t top12(fp x) {
	return fp_traits<fp>::bit_cast_to_ieee_uint32(x) >> 20;
}

template <typename fp>
constexpr fp __math_xflowf(uint32_t sign, float y) {
	// TODO: musl multiplies the result by y, which gives infinity or 0
	return fp(sign ? -y : y);
}

template <typename fp>
constexpr fp __math_oflowf(uint32_t sign) {
	return __math_xflowf<fp>(sign, 0x1p97f);
}

template <typename fp>
constexpr fp __math_uflowf(uint32_t sign) {
	return __math_xflowf<fp>(sign, 0x1p-95f);
}

template <typename fp>
constexpr fp __math_divzerof(uint32_t sign) {
	return fp(sign ? -std::numeric_limits<float>::infinity() : std::numeric_limits<float>::infinity());
}
} // namespace det_float::detail
