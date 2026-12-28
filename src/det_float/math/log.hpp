// Project: det-float, File: src/det_float/math/log.hpp

// Single-precision log function.
//
// Copyright (c) 2017-2018, Arm Limited.
// SPDX-License-Identifier: MIT

// Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
// This file is licensed under The 3-Clause BSD License, with full text available in the LICENSE file.
// Contributors: Sherry Ignatchenko, Serhii Iliukhin, Bobula Dalma, Császár Mátyás
#pragma once

#include <det_float/math/detail/utils.hpp>
#include <det_float/traits.hpp>

#include <cstdint>

namespace det_float::detail {
template <typename fp>
struct log_data {
	static constexpr fp tab[][2] = {
			{fp(float(0x1.661ec79f8f3bep+0)), fp(float(-0x1.57bf7808caadep-2))},
			{fp(float(0x1.571ed4aaf883dp+0)), fp(float(-0x1.2bef0a7c06ddbp-2))},
			{fp(float(0x1.49539f0f010bp+0)), fp(float(-0x1.01eae7f513a67p-2))},
			{fp(float(0x1.3c995b0b80385p+0)), fp(float(-0x1.b31d8a68224e9p-3))},
			{fp(float(0x1.30d190c8864a5p+0)), fp(float(-0x1.6574f0ac07758p-3))},
			{fp(float(0x1.25e227b0b8eap+0)), fp(float(-0x1.1aa2bc79c81p-3))},
			{fp(float(0x1.1bb4a4a1a343fp+0)), fp(float(-0x1.a4e76ce8c0e5ep-4))},
			{fp(float(0x1.12358f08ae5bap+0)), fp(float(-0x1.1973c5a611cccp-4))},
			{fp(float(0x1.0953f419900a7p+0)), fp(float(-0x1.252f438e10c1ep-5))},
			{fp(float(0x1p+0)), fp(float(0x0p+0))},
			{fp(float(0x1.e608cfd9a47acp-1)), fp(float(0x1.aa5aa5df25984p-5))},
			{fp(float(0x1.ca4b31f026aap-1)), fp(float(0x1.c5e53aa362eb4p-4))},
			{fp(float(0x1.b2036576afce6p-1)), fp(float(0x1.526e57720db08p-3))},
			{fp(float(0x1.9c2d163a1aa2dp-1)), fp(float(0x1.bc2860d22477p-3))},
			{fp(float(0x1.886e6037841edp-1)), fp(float(0x1.1058bc8a07ee1p-2))},
			{fp(float(0x1.767dcf5534862p-1)), fp(float(0x1.4043057b6ee09p-2))},
	};
	static constexpr fp ln2 = fp(float(0x1.62e42fefa39efp-1));
	static constexpr fp poly[3] = {
			fp(float(-0x1.00ea348b88334p-2)),
			fp(float(0x1.5575b0be00b6ap-2)),
			fp(float(-0x1.ffffef20a4123p-2))};
};

inline constexpr int log_table_bits = 4;
/// About sqrt(2)/2. The table covers the numbers from here up to twice of it
inline constexpr uint32_t log_table_start = bits_of_float(0x1.66p-1f);
} // namespace det_float::detail

namespace det_float {
template <typename fp>
[[nodiscard]] constexpr fp log(fp x) noexcept {
	using traits = fp_traits<fp>;
	uint32_t bits = x.to_bits();
	if (bits == detail::bits_of_float(1.f)) [[unlikely]]
		return fp(0.f);
	if (bits - detail::bits_of_float(0x1p-126f) >= traits::exponent_mask - detail::bits_of_float(0x1p-126f)) [[unlikely]] {
		if (traits::equal_to_zero(x))
			return detail::divide_by_zero_result<fp>(1);
		if (bits == traits::exponent_mask)
			return x;
		if (bits > traits::exponent_mask) // A negative number or a NaN
			return (x - x) / (x - x);
		/* x is subnormal, normalize it.  */
		bits = (x * fp(0x1p23f)).to_bits() - (23 << traits::significant_bit_count);
	}

	/* x = 2^k z; where z is in range [OFF,2*OFF] and exact.
	   The range is split into N subintervals.
	   The ith subinterval contains z and c is near its center.  */
	const uint32_t offset = bits - detail::log_table_start;
	const uint32_t i = (offset >> (traits::significant_bit_count - detail::log_table_bits)) % (1 << detail::log_table_bits);
	const int k = int32_t(offset) >> traits::significant_bit_count;
	const fp z = fp::from_bits(bits - (offset & ~traits::significand_mask));
	const fp invc = detail::log_data<fp>::tab[i][0];
	const fp logc = detail::log_data<fp>::tab[i][1];

	/* log(x) = log1p(z/c-1) + log(c) + k*Ln2 */
	const fp r = z * invc - fp(1.f);
	const fp y0 = logc + fp(float(k)) * detail::log_data<fp>::ln2;

	/* Pipelined polynomial evaluation to approximate log1p(r).  */
	const fp r2 = r * r;
	fp y = detail::log_data<fp>::poly[1] * r + detail::log_data<fp>::poly[2];
	y = detail::log_data<fp>::poly[0] * r2 + y;
	return y * r2 + (y0 + r);
}
} // namespace det_float
