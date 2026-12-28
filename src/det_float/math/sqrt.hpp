// Project: det-float, File: src/det_float/math/sqrt.hpp

// Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
// This file is licensed under The 3-Clause BSD License, with full text available in the LICENSE file.
// Contributors: Sherry Ignatchenko, Serhii Iliukhin, Bobula Dalma

#pragma once

#include <det_float/math/detail/utils.hpp>
#include <det_float/traits.hpp>

#include <cstdint>

namespace det_float::detail {
// clang-format off
inline constexpr uint16_t rsqrt_table[128] = {
		0xb451, 0xb2f0, 0xb196, 0xb044, 0xaef9, 0xadb6, 0xac79, 0xab43,
		0xaa14, 0xa8eb, 0xa7c8, 0xa6aa, 0xa592, 0xa480, 0xa373, 0xa26b,
		0xa168, 0xa06a, 0x9f70, 0x9e7b, 0x9d8a, 0x9c9d, 0x9bb5, 0x9ad1,
		0x99f0, 0x9913, 0x983a, 0x9765, 0x9693, 0x95c4, 0x94f8, 0x9430,
		0x936b, 0x92a9, 0x91ea, 0x912e, 0x9075, 0x8fbe, 0x8f0a, 0x8e59,
		0x8daa, 0x8cfe, 0x8c54, 0x8bac, 0x8b07, 0x8a64, 0x89c4, 0x8925,
		0x8889, 0x87ee, 0x8756, 0x86c0, 0x862b, 0x8599, 0x8508, 0x8479,
		0x83ec, 0x8361, 0x82d8, 0x8250, 0x81c9, 0x8145, 0x80c2, 0x8040,
		0xff02, 0xfd0e, 0xfb25, 0xf947, 0xf773, 0xf5aa, 0xf3ea, 0xf234,
		0xf087, 0xeee3, 0xed47, 0xebb3, 0xea27, 0xe8a3, 0xe727, 0xe5b2,
		0xe443, 0xe2dc, 0xe17a, 0xe020, 0xdecb, 0xdd7d, 0xdc34, 0xdaf1,
		0xd9b3, 0xd87b, 0xd748, 0xd61a, 0xd4f1, 0xd3cd, 0xd2ad, 0xd192,
		0xd07b, 0xcf69, 0xce5b, 0xcd51, 0xcc4a, 0xcb48, 0xca4a, 0xc94f,
		0xc858, 0xc764, 0xc674, 0xc587, 0xc49d, 0xc3b7, 0xc2d4, 0xc1f4,
		0xc116, 0xc03c, 0xbf65, 0xbe90, 0xbdbe, 0xbcef, 0xbc23, 0xbb59,
		0xba91, 0xb9cc, 0xb90a, 0xb84a, 0xb78c, 0xb6d0, 0xb617, 0xb560,
};
// clang-format on

template <typename fp>
[[nodiscard]] constexpr fp sqrt_in_integers(fp x) noexcept {
	using traits = fp_traits<fp>;
	constexpr auto mul32 = [](uint32_t a, uint32_t b) noexcept {
		return uint32_t((uint64_t(a) * b) >> 32);
	};

	uint32_t bits = x.to_bits();
	if (bits - bits_of_float(0x1p-126f) >= traits::exponent_mask - bits_of_float(0x1p-126f)) [[unlikely]] {
		if (traits::equal_to_zero(x) || bits == traits::exponent_mask)
			return x;
		if (bits > traits::exponent_mask) // A negative number or a NaN
			return (x - x) / (x - x);
		/* x is subnormal, normalize it.  */
		bits = (x * fp(0x1p23f)).to_bits() - (23 << traits::significant_bit_count);
	}

	/* x = 4^e m; with int e and m in [1, 4).  */
	const bool is_exponent_even = (bits & (traits::significand_mask + 1)) != 0;
	const uint32_t m = is_exponent_even ? (bits << 7) & ~(1u << 31) : (bits << 8) | 1u << 31;
	/* 2^e is the exponent part of the return value.  */
	const uint32_t result_exponent = ((bits >> 1) + (bits_of_float(1.f) >> 1)) & traits::exponent_mask;

	/* compute r ~ 1/sqrt(m), s ~ sqrt(m) with 2 goldschmidt iterations.  */
	constexpr uint32_t three = 0xc000'0000;
	uint32_t r = uint32_t(rsqrt_table[(bits >> 17) % 128]) << 16;
	/* |r*sqrt(m) - 1| < 0x1p-8 */
	uint32_t s = mul32(m, r);
	/* |s/sqrt(m) - 1| < 0x1p-8 */
	uint32_t u = three - mul32(s, r);
	r = mul32(r, u) << 1;
	/* |r*sqrt(m) - 1| < 0x1.7bp-16 */
	s = mul32(s, u) << 1;
	/* |s/sqrt(m) - 1| < 0x1.7bp-16 */
	u = three - mul32(s, r);
	s = mul32(s, u);
	/* -0x1.03p-28 < s/sqrt(m) - 1 < 0x1.fp-31 */
	s = (s - 1) >> 6;
	/* s < sqrt(m) < s + 0x1.08p-23 */

	/* compute nearest rounded result.  */
	const uint32_t remainder = (m << 16) - s * s;
	s += (s - remainder) >> 31;
	return fp::from_bits(result_exponent | (s & traits::significand_mask));
}
} // namespace det_float::detail

namespace det_float {
template <typename fp>
[[nodiscard]] constexpr fp sqrt(fp x) noexcept {
	// Both ways give the same bits, because IEEE 754 requires the nearest float
	if consteval {
		return detail::sqrt_in_integers(x);
	}
	if constexpr (requires { fp_traits<fp>::sqrt(x); })
		return fp_traits<fp>::sqrt(x);
	else
		return detail::sqrt_in_integers(x);
}
} // namespace det_float
