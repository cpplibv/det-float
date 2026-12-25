/*
Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
This file is licensed under The 3-Clause BSD License, with full text available at the end of the file.
Contributors: Sherry Ignatchenko, Victor Istomin, Bobula Dalma, Császár Mátyás
*/

#ifndef sixit_dmath_gamefloat_ieee_float_inline_asm_h_included
#define sixit_dmath_gamefloat_ieee_float_inline_asm_h_included

#include "sixit/core/cpual/ieeefloat_inline_asm.h"
#include "sixit/core/guidelines.h"
#include "sixit/dmath/traits.h"
#include <bit>
#include <concepts>
#include <cstdint>
#include <limits>
#include <type_traits>

namespace sixit::rw {
// forward declaration to avoid sixit::rw dependency
template <typename T>
struct member_type_alias;
} // namespace sixit::rw

namespace sixit::dmath {

// several architectures support ieee_float_inline_asm
#if defined(SIXIT_CPU_X64) || defined(SIXIT_CPU_X86) || defined(SIXIT_CPU_RISCV64) || defined(SIXIT_CPU_RISCV32) || \
		(defined(SIXIT_COMPILER_ANY_GCC_OR_CLANG) && defined(SIXIT_CPU_ARM64))

/**
 * @brief SIMD-based deterministic float implementation
 */
class ieee_float_inline_asm {
	cpual::asm_float_t data = {};

	/// The raw CPU type. When it is float, the public constructor covers it
	template <typename SimdFloat>
		requires(std::is_same_v<SimdFloat, cpual::asm_float_t> && !std::is_same_v<SimdFloat, float>)
	constexpr ieee_float_inline_asm(SimdFloat xmm) : data(xmm) {
	}

public:
	constexpr float to_float() const {
		return cpual::ieee_asm_to_float(data);
	}

	constexpr ieee_float_inline_asm() noexcept = default;

	constexpr ieee_float_inline_asm(float f) : data(cpual::ieee_asm_from_float(f)) {}

	/// Truncates toward zero. A value that does not fit gives the nearest limit of T, and NaN gives 0
	template <std::integral T>
		requires(!std::same_as<T, bool> && sizeof(T) <= sizeof(int64_t))
	constexpr explicit operator T() const;

	constexpr ieee_float_inline_asm operator+(ieee_float_inline_asm other) const {
		return cpual::ieee_add_float(data, other.data);
	}

	constexpr ieee_float_inline_asm operator-(ieee_float_inline_asm other) const {
		return cpual::ieee_subtract_float(data, other.data);
	}

	constexpr ieee_float_inline_asm operator*(ieee_float_inline_asm other) const {
		return cpual::ieee_multiply_float(data, other.data);
	}

	constexpr ieee_float_inline_asm operator/(ieee_float_inline_asm other) const {
		return cpual::ieee_divide_float(data, other.data);
	}

	constexpr ieee_float_inline_asm& operator+=(ieee_float_inline_asm other) {
		return *this = cpual::ieee_add_float(data, other.data);
	}

	constexpr ieee_float_inline_asm& operator-=(ieee_float_inline_asm other) {
		return *this = cpual::ieee_subtract_float(data, other.data);
	}

	constexpr ieee_float_inline_asm& operator*=(ieee_float_inline_asm other) {
		return *this = cpual::ieee_multiply_float(data, other.data);
	}

	constexpr ieee_float_inline_asm& operator/=(ieee_float_inline_asm other) {
		return *this = cpual::ieee_divide_float(data, other.data);
	}

	constexpr bool operator<(ieee_float_inline_asm other) const {
		return cpual::ieee_cmp_lt_float(data, other.data);
	}

	constexpr bool operator<=(ieee_float_inline_asm other) const {
		return cpual::ieee_cmp_le_float(data, other.data);
	}

	constexpr bool operator==(ieee_float_inline_asm other) const {
		return cpual::ieee_cmp_eq_float(data, other.data);
	}

	constexpr bool operator>(ieee_float_inline_asm other) const {
		return other < *this;
	}

	constexpr bool operator>=(ieee_float_inline_asm other) const {
		return other <= *this;
	}

	constexpr ieee_float_inline_asm operator-() const {
		return ieee_float_inline_asm(cpual::ieee_neg_float(data));
	}

private:
	struct rw_alias {
		using value_type = ieee_float_inline_asm;
		using alias_type = float;
		using type = float; // todo: ask DI for rw refactoring to use alias_type instead?

		static constexpr alias_type value2alias(const value_type& value) {
			return value.to_float();
		}

		static constexpr value_type alias2value(alias_type value) {
			return {value};
		}
	};

	friend struct rw::member_type_alias<ieee_float_inline_asm>;
};

template <>
struct fp_traits<ieee_float_inline_asm> {
	static constexpr bool is_valid_fp = true;
	static constexpr bool is_deterministic = true;
	static constexpr bool is_fixed_point = false;
	static constexpr bool is_supported = true;

	static constexpr const char* display_name = "ieee_float_inline_asm";

	using intermediate_type = float;
	using fixed_point_type = void*;
	static constexpr int significant_bit_count = 23;
	static constexpr int32_t exponent_bias = 127;
	static constexpr uint32_t sign_mask = 0x8000'0000;
	static constexpr uint32_t exponent_mask = 0x7f80'0000;
	static constexpr uint32_t significand_mask = 0x007f'ffff;

	static constexpr bool isnan(ieee_float_inline_asm val) {
		// `exp == all_ones && mantissa > 0`
		return (bit_cast_to_ieee_uint32(val) & ~sign_mask) > exponent_mask;
	}

	static constexpr bool isinf(ieee_float_inline_asm val) {
		// `exp == all_ones && mantissa == 0`
		return (bit_cast_to_ieee_uint32(val) & ~sign_mask) == exponent_mask;
	}

	static constexpr bool isfinite(ieee_float_inline_asm val) {
		// `exp < all_ones`
		return (bit_cast_to_ieee_uint32(val) & ~sign_mask) < exponent_mask;
	}

	static constexpr int32_t get_exp(ieee_float_inline_asm val) {
		return int32_t((bit_cast_to_ieee_uint32(val) & exponent_mask) >> significant_bit_count) - exponent_bias;
	}

	static constexpr int32_t get_mantissa(ieee_float_inline_asm val) {
		const bool is_normal = get_exp(val) > -exponent_bias;
		const int32_t magnitude = (bit_cast_to_ieee_uint32(val) & significand_mask) | uint32_t(is_normal) << significant_bit_count;
		return get_sign(val) ? -magnitude : magnitude;
	}

	static constexpr bool set_exp(ieee_float_inline_asm& val, int exp) {
		SIXIT_ASSUMERT(exp >= -exponent_bias && exp <= exponent_bias);
		if (exp < -exponent_bias || exp > exponent_bias)
			return false;

		const uint32_t exponent_bits = uint32_t(exp + exponent_bias) << significant_bit_count;
		val = bit_cast_from_ieee_uint32((bit_cast_to_ieee_uint32(val) & ~exponent_mask) | exponent_bits);
		return true;
	}

	/// Undefined when the value does not fit. The conversion operator of the class handles every value
	static constexpr int64_t fp2int64(ieee_float_inline_asm val) {
		return int64_t(val.to_float());
	}

	static constexpr uint32_t bit_cast_to_ieee_uint32(ieee_float_inline_asm val) {
		return std::bit_cast<uint32_t>(val.to_float());
	}

	static constexpr bool get_sign(ieee_float_inline_asm val) {
		return (bit_cast_to_ieee_uint32(val) & sign_mask) != 0;
	}

	static constexpr bool equal_to_zero(ieee_float_inline_asm val) {
		return (bit_cast_to_ieee_uint32(val) & ~sign_mask) == 0;
	}

	static constexpr ieee_float_inline_asm bit_cast_from_ieee_uint32(uint32_t val) {
		return std::bit_cast<float>(val);
	}

	static constexpr auto to_fallback(ieee_float_inline_asm val) {
		return val;
	}
};

template <std::integral T>
	requires(!std::same_as<T, bool> && sizeof(T) <= sizeof(int64_t))
constexpr ieee_float_inline_asm::operator T() const {
	using limits = std::numeric_limits<T>;
	using traits = fp_traits<ieee_float_inline_asm>;
	// One past max(): a float cannot represent max() itself for the wide types
	constexpr uint32_t upper_limit_bits = std::bit_cast<uint32_t>(float(limits::max() / 2 + 1) * 2.f);

	const uint32_t bits = traits::bit_cast_to_ieee_uint32(*this);

	// The bits of floats without a sign have the order of their values, with infinity and NaN at the end. One integer
	// compare therefore finds every value that does not fit. For an unsigned T, the sign bit rejects negative values
	if ((std::signed_integral<T> ? bits & ~traits::sign_mask : bits) < upper_limit_bits) [[likely]]
		return T(to_float());
	if (traits::isnan(*this))
		return 0;
	return traits::get_sign(*this) ? limits::min() : limits::max();
}

#else // unsupported platform

// a stub as the ieee_float_inline_asm is not supported on this platform
class ieee_float_inline_asm {
public:
	struct rw_alias {
	};
};

template <>
struct fp_traits<ieee_float_inline_asm> {
	// not implemented for this platform
	static constexpr bool is_supported = false;
};

#endif

} // namespace sixit::dmath

template <>
struct sixit::rw::member_type_alias<sixit::dmath::ieee_float_inline_asm> : sixit::dmath::ieee_float_inline_asm::rw_alias {
};

#endif // sixit_dmath_gamefloat_ieee_float_inline_asm_h_included

/*
The 3-Clause BSD License

Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.

Contributors: Sherry Ignatchenko, Victor Istomin, Bobula Dalma, Császár Mátyás

Redistribution and use in source and binary forms, with or without modification,
are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice,
this list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright notice,
this list of conditions and the following disclaimer in the documentation
and/or other materials provided with the distribution.

3. Neither the name of the copyright holder nor the names of its contributors
may be used to endorse or promote products derived from this software
without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
(INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED
AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/
