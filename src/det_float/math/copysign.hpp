// Project: det-float, File: src/det_float/math/copysign.hpp

// Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
// This file is licensed under The 3-Clause BSD License, with full text available in the LICENSE file.
// Contributors: Bobula Dalma

#pragma once

#include <det_float/traits.hpp>

#include <cstdint>

namespace det_float {
/// The bits of magnitude with the sign bit of sign. Exact for every input, and a NaN keeps its payload
template <typename fp>
[[nodiscard]] constexpr fp copysign(fp magnitude, fp sign) noexcept {
	constexpr uint32_t sign_mask = fp_traits<fp>::sign_mask;
	return fp::from_bits((magnitude.to_bits() & ~sign_mask) | (sign.to_bits() & sign_mask));
}
} // namespace det_float
