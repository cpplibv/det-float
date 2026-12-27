// Single-precision e^x function.
//
// Copyright (c) 2017-2018, Arm Limited.
// SPDX-License-Identifier: MIT

// Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
// This file is licensed under The 3-Clause BSD License, with full text available in the LICENSE file.
// Contributors: Sherry Ignatchenko, Serhii Iliukhin, Bobula Dalma
#pragma once

#include <det_float/math/detail/utils.hpp>

#include <bit>
#include <cstdint>
#include <limits>

namespace det_float::detail {
constexpr int exp_table_bits = 5;
constexpr int exp_poly_order = 3;

/// N in the comments below
constexpr int exp_table_size = 1 << exp_table_bits;

template <typename fp>
struct exp_data {
	/* tab[i] = uint(2^(i/N)) - (i << 52-BITS)
	   used for computing 2^(k/N) for an int |k| < 150 N as
	   double(tab[k%N] + (k << 52-BITS)) */
	// clang-format off
	static constexpr uint64_t tab[1 << exp_table_bits] = {
			0x3ff0000000000000, 0x3fefd9b0d3158574, 0x3fefb5586cf9890f, 0x3fef9301d0125b51,
			0x3fef72b83c7d517b, 0x3fef54873168b9aa, 0x3fef387a6e756238, 0x3fef1e9df51fdee1,
			0x3fef06fe0a31b715, 0x3feef1a7373aa9cb, 0x3feedea64c123422, 0x3feece086061892d,
			0x3feebfdad5362a27, 0x3feeb42b569d4f82, 0x3feeab07dd485429, 0x3feea47eb03a5585,
			0x3feea09e667f3bcd, 0x3fee9f75e8ec5f74, 0x3feea11473eb0187, 0x3feea589994cce13,
			0x3feeace5422aa0db, 0x3feeb737b0cdc5e5, 0x3feec49182a3f090, 0x3feed503b23e255d,
			0x3feee89f995ad3ad, 0x3feeff76f2fb5e47, 0x3fef199bdd85529c, 0x3fef3720dcef9069,
			0x3fef5818dcfba487, 0x3fef7c97337b9b5f, 0x3fefa4afa2a490da, 0x3fefd0765b6e4540,
	};
	// clang-format on

	static constexpr double shift = 0x1.8p+52;
	static constexpr double invln2_scaled = 0x1.71547652b82fep+0 * exp_table_size;
	static constexpr fp poly_scaled[exp_poly_order] = {
			fp(float(0x1.c6af84b912394p-5 / exp_table_size / exp_table_size / exp_table_size)),
			fp(float(0x1.ebfce50fac4f3p-3 / exp_table_size / exp_table_size)),
			fp(float(0x1.62e42ff0c52d6p-1 / exp_table_size))}; // must_be_double
};
} // namespace det_float::detail

namespace det_float {
/*ULP error: 0.502 (nearest rounding.)
Relative error: 1.69 * 2^-34 in [-ln2/64, ln2/64] (before rounding.)
Wrong count: 170635 (all nearest rounding wrong results with fma.)
Non-nearest ULP error: 1 (rounded ULP error)
*/
template <typename fp>
[[nodiscard]] constexpr fp exp(fp x) noexcept {
	uint32_t abstop;
	uint64_t ki, t;
	fp r, r2, y, s; // must_be_double

	double xd = std::bit_cast<float>(x.to_bits());
	double z, kd;

	abstop = detail::top12(x) & 0x7ff;
	if (abstop >= detail::top12(fp(88.0f))) [[unlikely]] {
		/* |x| >= 88 or x is nan.  */
		if (x.to_bits() ==
				fp(/*-INFINITY*/ -std::numeric_limits<float>::infinity()).to_bits())
			return 0.0f;
		if (abstop >= detail::top12(fp(std::numeric_limits<float>::infinity())))
			return x + x;
		if (x > fp(0x1.62e42ep6f)) /* x > log(0x1p128) ~= 88.72 */
			return detail::overflow_result<fp>(0);
		if (x < fp(-0x1.9fe368p6f)) /* x < log(0x1p-150) ~= -103.97 */
			return detail::underflow_result<fp>(0);
	}

	/* x*N/Ln2 = k + r with r in [-1/2, 1/2] and int k.  */
	z = detail::exp_data<fp>::invln2_scaled * xd;

	/* Round and convert z to int, the result is in [-150*N, 128*N] and
	   ideally ties-to-even rule is used, otherwise the magnitude of r
	   can be bigger which gives larger approximation error.  */
	kd = z + detail::exp_data<fp>::shift;
	ki = std::bit_cast<uint64_t>(kd);
	kd -= detail::exp_data<fp>::shift;
	r = fp(float(z - kd));

	/* exp(x) = 2^(k/N) * 2^(r/N) ~= s * (C0*r^3 + C1*r^2 + C2*r + 1) */
	t = detail::exp_data<fp>::tab[ki % detail::exp_table_size];
	t += ki << (52 - detail::exp_table_bits);
	s = fp(float(std::bit_cast<double>(t)));
	fp z1 = detail::exp_data<fp>::poly_scaled[0] * r + detail::exp_data<fp>::poly_scaled[1];
	r2 = r * r;
	y = detail::exp_data<fp>::poly_scaled[2] * r + fp(1.f);
	y = z1 * r2 + y;
	y = y * s;
	return y;
}
} // namespace det_float
