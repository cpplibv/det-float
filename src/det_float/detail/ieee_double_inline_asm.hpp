// Project: det-float, File: src/det_float/detail/ieee_double_inline_asm.hpp

// Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
// This file is licensed under The 3-Clause BSD License, with full text available in the LICENSE file.
// Contributors: Sherry Ignatchenko, Victor Istomin, Bobula Dalma, Császár Mátyás

#pragma once

#include <det_float/detail/asm_operations.hpp>

#include <bit>
#include <concepts>
#include <cstdint>

namespace det_float::detail {
// GCC then rounds the double constants of the math functions to float, which changes the results
static_assert(0.1 != double(0.1f), "Det Float does not support -fsingle-precision-constant");

/// The intermediate type of ieee_float_inline_asm: a deterministic double with the operations that the math functions use
class ieee_double_inline_asm {
	asm_double_t data;

	/// The raw CPU type. When it is double, the public constructor covers it
	template <std::same_as<asm_double_t> SimdDouble>
		requires(!std::same_as<SimdDouble, double>)
	constexpr ieee_double_inline_asm(SimdDouble xmm) noexcept : data(xmm) {
	}

public:
	constexpr ieee_double_inline_asm(double d) noexcept : data(ieee_asm_from_double(d)) {}

	constexpr ieee_double_inline_asm(float f) noexcept : data(ieee_float_to_double(ieee_asm_from_float(f))) {}

	/// The nearest double
	constexpr explicit ieee_double_inline_asm(int64_t value) noexcept : data(ieee_int64_to_double(value)) {}

	/// The nearest float
	[[nodiscard]] constexpr float to_float() const noexcept {
		return ieee_asm_to_float(ieee_double_to_float(data));
	}

	[[nodiscard]] constexpr uint64_t to_bits() const noexcept {
		return std::bit_cast<uint64_t>(ieee_asm_to_double(data));
	}

	[[nodiscard]] constexpr ieee_double_inline_asm operator+(ieee_double_inline_asm other) const noexcept {
		return ieee_add_double(data, other.data);
	}

	[[nodiscard]] constexpr ieee_double_inline_asm operator-(ieee_double_inline_asm other) const noexcept {
		return ieee_subtract_double(data, other.data);
	}

	[[nodiscard]] constexpr ieee_double_inline_asm operator*(ieee_double_inline_asm other) const noexcept {
		return ieee_multiply_double(data, other.data);
	}

	[[nodiscard]] constexpr ieee_double_inline_asm operator/(ieee_double_inline_asm other) const noexcept {
		return ieee_divide_double(data, other.data);
	}
};
} // namespace det_float::detail
