// Project: det-float, File: src/det_float/math/round.hpp

// Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
// This file is licensed under The 3-Clause BSD License, with full text available in the LICENSE file.
// Contributors: Sherry Ignatchenko, Serhii Iliukhin, Bobula Dalma
#pragma once

#include <det_float/traits.hpp>

#include <cstdint>

namespace det_float {
template <typename fp>
[[nodiscard]] constexpr fp round(fp val) noexcept {
	// From 2^23 on, floats have no fraction bits. NaN and infinity also return here
	if (fp_traits<fp>::get_exp(val) >= 23)
		return val;

	// The constants take the sign of val on purpose: a branch on the sign is slow when signs are random
	const uint32_t sign = val.to_bits() & 0x8000'0000;
	const auto with_sign = [sign](uint32_t bits) noexcept { return fp::from_bits(bits | sign); };

	// Adding 2^23 pushes the fraction bits out, which rounds to the nearest integer, ties to even
	const fp shift = with_sign(0x4b00'0000); // 2^23
	fp y = val + shift - shift;
	// A tie went toward zero: y - val is exactly 0.5 with the opposite sign
	if ((y - val).to_bits() == (0xbf00'0000 ^ sign))
		y = y + with_sign(0x3f80'0000); // 1

	// Keeps -0 for inputs such as -0.3
	return with_sign(y.to_bits());
}
} // namespace det_float
