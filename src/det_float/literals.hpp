// Project: det-float, File: src/det_float/literals.hpp

// Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
// This file is licensed under The 3-Clause BSD License, with full text available in the LICENSE file.
// Contributors: Bobula Dalma

#pragma once

#include <det_float/ieee_float_inline_asm.hpp>
#include <det_float/math/detail/utils.hpp>
#include <det_float/math/isfinite.hpp>

#include <bit>
#include <cstdint>
#include <limits>

namespace det_float {
namespace detail {
// Not constexpr on purpose: a literal that calls one of them does not compile, and the error shows the name
inline void literal_is_too_large_for_a_float() noexcept {}
inline void literal_is_not_zero_but_rounds_to_zero() noexcept {}
inline void literal_is_too_close_to_the_middle_of_two_floats_use_the_suffix_f() noexcept {}
inline void a_float_cannot_hold_this_integer_literal_exactly() noexcept {}
} // namespace detail

inline namespace literals {
/// The nearest float to the written number. A number that rounds to infinity does not compile, and neither does one that
/// is not 0 but rounds to 0, or one that a double cannot tell from the middle of two floats
[[nodiscard]] consteval ieee_float_inline_asm operator""_df(long double value) noexcept {
	using limits = std::numeric_limits<double>;
	constexpr int fraction_bit_count = limits::digits - 1;
	constexpr int exponent_bias = limits::max_exponent - 1;
	constexpr uint64_t implicit_bit = uint64_t(1) << fraction_bit_count;

	if (value == 0)
		return 0.f;

	// The compiler has already rounded the written number, and the precision of long double depends on the platform.
	// A second rounding goes wrong only from the middle of two floats. Every long double can hold a double, so the
	// check has the same precision everywhere.
	// The second rounding uses integers, because a cast to float does not round in MSVC with /fp:fast
	const uint64_t bits = std::bit_cast<uint64_t>(static_cast<double>(value));
	const int biased_exponent = int(bits >> fraction_bit_count);
	const bool is_normal = biased_exponent != 0;
	const uint64_t mantissa = (bits & (implicit_bit - 1)) | (is_normal ? implicit_bit : 0);
	const int exponent = (is_normal ? biased_exponent : 1) - exponent_bias - fraction_bit_count;
	if (mantissa == 0)
		detail::literal_is_not_zero_but_rounds_to_zero();

	// A quarter of the lowest bit below and above the number. Only around the middle do they round to different floats
	const auto below = detail::nearest_float<ieee_float_inline_asm>(4 * mantissa - 1, exponent - 2);
	const auto above = detail::nearest_float<ieee_float_inline_asm>(4 * mantissa + 1, exponent - 2);
	if (!isfinite(above))
		detail::literal_is_too_large_for_a_float();
	if (below.to_bits() == 0)
		detail::literal_is_not_zero_but_rounds_to_zero();
	if (below.to_bits() != above.to_bits())
		detail::literal_is_too_close_to_the_middle_of_two_floats_use_the_suffix_f();
	return above;
}

/// An integer that a float cannot hold exactly, such as 16'777'217_df, does not compile
[[nodiscard]] consteval ieee_float_inline_asm operator""_df(unsigned long long value) noexcept {
	if (std::bit_width(value) - std::countr_zero(value) > std::numeric_limits<ieee_float_inline_asm>::digits)
		detail::a_float_cannot_hold_this_integer_literal_exactly();
	return ieee_float_inline_asm(value);
}
} // namespace literals
} // namespace det_float
