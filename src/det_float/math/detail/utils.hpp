// Project: det-float, File: src/det_float/math/detail/utils.hpp

// Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
// This file is licensed under The 3-Clause BSD License, with full text available in the LICENSE file.
// Contributors: Sherry Ignatchenko, Serhii Iliukhin, Bobula Dalma
#pragma once

#include <det_float/traits.hpp>

#include <cstdint>

namespace det_float::detail {
template <typename fp>
[[nodiscard]] constexpr fp divide_by_zero_result(uint32_t sign) noexcept {
	using traits = fp_traits<fp>;
	// From bits, because fast math makes the infinity of float undefined
	return fp::from_bits(sign * traits::sign_mask + traits::exponent_mask);
}
} // namespace det_float::detail
