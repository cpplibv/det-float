// Project: det-float, File: src/det_float/detail/asm_operations.hpp

// Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
// This file is licensed under The 3-Clause BSD License, with full text available in the LICENSE file.
// Contributors: Sherry Ignatchenko, Dmytro Ivanchykhin, Victor Istomin, Marcos Bracco, Vladyslav Merais, Bobula Dalma

#pragma once

// clang-cl also defines _MSC_VER, but it supports the inline asm
#if defined(_MSC_VER) && !defined(__clang__) && defined(_M_X64)
#	define DET_FLOAT_X64_INTRINSICS
#	include <emmintrin.h>
#endif

#include <bit>
#include <cstdint>

namespace det_float::detail {

// @cond
#if defined(DET_FLOAT_X64_INTRINSICS)
using asm_float_t = ::__m128;
using asm_double_t = ::__m128d;

/// Not constexpr on purpose: a constant expression that calls it does not compile, and the error shows this name
inline void msvc_cannot_hold_a_signaling_nan_during_consteval() noexcept {}

// Constant expressions keep the value in m128_u32, because MSVC changes a float there: it makes a signaling NaN quiet,
// and with /fp:fast it calculates in double, so 1.5f + 0x1p23f - 0x1p23f gives 1.5f instead of 2.f.
// A cast or '#pragma float_control(precise, on)' does not round to float, but the conversion to bits does
[[nodiscard]] constexpr asm_float_t ieee_asm_from_bits(uint32_t bits) noexcept {
	if consteval {
		return {.m128_u32 = {bits}};
	}
	const float f = std::bit_cast<float>(bits);
	return _mm_load_ss(&f);
}

[[nodiscard]] constexpr uint32_t ieee_asm_to_bits(asm_float_t value) noexcept {
	if consteval {
		return value.m128_u32[0];
	}
	return std::bit_cast<uint32_t>(_mm_cvtss_f32(value));
}

[[nodiscard]] constexpr float ieee_asm_to_float(asm_float_t value) noexcept {
	if consteval {
		const uint32_t bits = ieee_asm_to_bits(value);
		const uint32_t magnitude = bits & 0x7fff'ffff;
		if (magnitude > 0x7f80'0000 && magnitude < 0x7fc0'0000)
			msvc_cannot_hold_a_signaling_nan_during_consteval();
		return std::bit_cast<float>(bits);
	}
	return _mm_cvtss_f32(value);
}

[[nodiscard]] constexpr asm_float_t ieee_asm_from_float(float f) noexcept {
	if consteval {
		return ieee_asm_from_bits(std::bit_cast<uint32_t>(f));
	}
	return _mm_load_ss(&f);
}

[[nodiscard]] constexpr asm_float_t ieee_add_float(asm_float_t a, asm_float_t b) noexcept {
	if consteval {
		return ieee_asm_from_float(ieee_asm_to_float(a) + ieee_asm_to_float(b));
	}
	return _mm_add_ss(a, b);
}

[[nodiscard]] constexpr asm_float_t ieee_subtract_float(asm_float_t a, asm_float_t b) noexcept {
	if consteval {
		return ieee_asm_from_float(ieee_asm_to_float(a) - ieee_asm_to_float(b));
	}
	return _mm_sub_ss(a, b);
}

[[nodiscard]] constexpr asm_float_t ieee_multiply_float(asm_float_t a, asm_float_t b) noexcept {
	if consteval {
		return ieee_asm_from_float(ieee_asm_to_float(a) * ieee_asm_to_float(b));
	}
	// A hack related to '/fp:fast' or '/fp:contract' options below:
	// The compliler may fuse `x += a * b` into a single fmadd instruction, affecting determinism.
	// Workaround: make multiplication result made observable by broadcasting it into unused part of XMM register
	__m128 result = _mm_mul_ss(a, b);
	return _mm_movelh_ps(result, result);
}

[[nodiscard]] constexpr asm_float_t ieee_divide_float(asm_float_t a, asm_float_t b) noexcept {
	if consteval {
		return ieee_asm_from_float(ieee_asm_to_float(a) / ieee_asm_to_float(b));
	}
	// A hack related to '/fp:fast' or '/fp:contract' options below:
	// The compliler may fuse `x += a * b` into a single fmadd instruction, affecting determinism.
	// Workaround: make multiplication result made observable by broadcasting it into unused part of XMM register
	__m128 result = _mm_div_ss(a, b);
	return _mm_movelh_ps(result, result);
}

/**
 * @brief `a` less-than `b`
 */
[[nodiscard]] constexpr bool ieee_cmp_lt_float(asm_float_t a, asm_float_t b) noexcept {
	if consteval {
		return ieee_asm_to_float(a) < ieee_asm_to_float(b);
	}
	return _mm_ucomilt_ss(a, b) != 0;
}

/**
 * @brief `a` is less or equal to `b`
 */
[[nodiscard]] constexpr bool ieee_cmp_le_float(asm_float_t a, asm_float_t b) noexcept {
	if consteval {
		return ieee_asm_to_float(a) <= ieee_asm_to_float(b);
	}
	return _mm_ucomile_ss(a, b) != 0;
}

/**
 * @brief `a` is equal to `b`
 */
[[nodiscard]] constexpr bool ieee_cmp_eq_float(asm_float_t a, asm_float_t b) noexcept {
	if consteval {
		return ieee_asm_to_float(a) == ieee_asm_to_float(b);
	}
	return _mm_ucomieq_ss(a, b) != 0;
}

/**
 * @brief return -a;
 */
[[nodiscard]] constexpr asm_float_t ieee_neg_float(asm_float_t a) noexcept {
	if consteval {
		return ieee_asm_from_bits(ieee_asm_to_bits(a) ^ 0x8000'0000);
	}
	return _mm_xor_ps(a, _mm_set_ss(-0.f));
}

[[nodiscard]] inline asm_float_t ieee_sqrt_float(asm_float_t value) noexcept {
	return _mm_sqrt_ss(value);
}

[[nodiscard]] constexpr double ieee_asm_to_double(asm_double_t value) noexcept {
	if consteval {
		return value.m128d_f64[0];
	}
	return _mm_cvtsd_f64(value);
}

[[nodiscard]] constexpr asm_double_t ieee_asm_from_double(double d) noexcept {
	if consteval {
		return {.m128d_f64 = {d}};
	}
	return _mm_load_sd(&d);
}

[[nodiscard]] constexpr asm_double_t ieee_add_double(asm_double_t a, asm_double_t b) noexcept {
	if consteval {
		return ieee_asm_from_double(ieee_asm_to_double(a) + ieee_asm_to_double(b));
	}
	return _mm_add_sd(a, b);
}

[[nodiscard]] constexpr asm_double_t ieee_subtract_double(asm_double_t a, asm_double_t b) noexcept {
	if consteval {
		return ieee_asm_from_double(ieee_asm_to_double(a) - ieee_asm_to_double(b));
	}
	return _mm_sub_sd(a, b);
}

// The products and quotients fill the unused half of the register for the same reason as in ieee_multiply_float
[[nodiscard]] constexpr asm_double_t ieee_multiply_double(asm_double_t a, asm_double_t b) noexcept {
	if consteval {
		return ieee_asm_from_double(ieee_asm_to_double(a) * ieee_asm_to_double(b));
	}
	const __m128d result = _mm_mul_sd(a, b);
	return _mm_unpacklo_pd(result, result);
}

[[nodiscard]] constexpr asm_double_t ieee_divide_double(asm_double_t a, asm_double_t b) noexcept {
	if consteval {
		return ieee_asm_from_double(ieee_asm_to_double(a) / ieee_asm_to_double(b));
	}
	const __m128d result = _mm_div_sd(a, b);
	return _mm_unpacklo_pd(result, result);
}

[[nodiscard]] constexpr asm_double_t ieee_float_to_double(asm_float_t value) noexcept {
	if consteval {
		return ieee_asm_from_double(ieee_asm_to_float(value));
	}
	return _mm_cvtss_sd(_mm_setzero_pd(), value);
}

/// The nearest double
[[nodiscard]] constexpr asm_double_t ieee_int64_to_double(int64_t value) noexcept {
	if consteval {
		return ieee_asm_from_double(double(value));
	}
	return _mm_cvtsi64_sd(_mm_setzero_pd(), value);
}

/// The nearest float
[[nodiscard]] constexpr asm_float_t ieee_double_to_float(asm_double_t value) noexcept {
	if consteval {
		return ieee_asm_from_float(static_cast<float>(ieee_asm_to_double(value)));
	}
	return _mm_cvtsd_ss(_mm_setzero_ps(), value);
}

#elif defined(__x86_64__)
using asm_float_t = float;
using asm_double_t = double;

// GCC saves instructions with a constant in memory. Given that choice, Clang writes every operand to memory first
#	ifdef __clang__
#		define DET_FLOAT_X64_OPERAND "x"
#	else
#		define DET_FLOAT_X64_OPERAND "xm"
#	endif

[[nodiscard]] constexpr asm_float_t ieee_add_float(asm_float_t a, asm_float_t b) noexcept {
	if consteval {
		return a + b;
	}
	asm("addss %[rhs], %[a]" : [a] "+x"(a) : [rhs] DET_FLOAT_X64_OPERAND(b));
	return a;
}
[[nodiscard]] constexpr asm_float_t ieee_subtract_float(asm_float_t a, asm_float_t b) noexcept {
	if consteval {
		return a - b;
	}
	asm("subss %[rhs], %[a]" : [a] "+x"(a) : [rhs] DET_FLOAT_X64_OPERAND(b));
	return a;
}
[[nodiscard]] constexpr asm_float_t ieee_multiply_float(asm_float_t a, asm_float_t b) noexcept {
	if consteval {
		return a * b;
	}
	asm("mulss %[rhs], %[a]" : [a] "+x"(a) : [rhs] DET_FLOAT_X64_OPERAND(b));
	return a;
}
[[nodiscard]] constexpr asm_float_t ieee_divide_float(asm_float_t a, asm_float_t b) noexcept {
	if consteval {
		return a / b;
	}
	asm("divss %[rhs], %[a]" : [a] "+x"(a) : [rhs] DET_FLOAT_X64_OPERAND(b));
	return a;
}

/**
 * @brief `a` less-than `b`
 */
[[nodiscard]] constexpr bool ieee_cmp_lt_float(asm_float_t a, asm_float_t b) noexcept {
	if consteval {
		return a < b;
	}
	// tricky code: `ucomiss` sets flag not in the way int comparisons do, so the
	// conventional way is to implement it via `b > a`
	bool result;
	asm(
			"ucomiss %[rhs], %[lhs] \n\t" // EFLAGS {ZF,PF,CF}: nan=111; less=001; greater=000; equal=100
			: "=@cca"(result)             // result = EFLAGS[ZF] == 0 && EFLAGS[CF] == 0;
			: [lhs] "x"(b), [rhs] "x"(a)  // ... i.e. `b > a`
			: "cc");
	return result;
}

/**
 * @brief `a` is less or equal to `b`
 */
[[nodiscard]] constexpr bool ieee_cmp_le_float(asm_float_t a, asm_float_t b) noexcept {
	if consteval {
		return a <= b;
	}
	// tricky code: `ucomiss` sets flag not in the way int comparisons do, so the
	// conventional way is to implement it via `b >= a`
	bool result;
	asm(
			"ucomiss %[rhs], %[lhs] \n\t" // EFLAGS {ZF,PF,CF}: nan=111; less=001; greater=000; equal=100
			: "=@ccnb"(result)            // result = 'b' not below 'a' (CF=0)
			: [lhs] "x"(b), [rhs] "x"(a)  // ... i.e. `b >= a`
			: "cc");
	return result;
}

/**
 * @brief `a` is equal to `b`
 */
[[nodiscard]] constexpr bool ieee_cmp_eq_float(asm_float_t a, asm_float_t b) noexcept {
	if consteval {
		return a == b;
	}
	int result = {};
	int zero = {}; // let the compiler be in charge of register allocation to hold 0 constant
	asm(
			"comiss %[rhs], %[lhs]     \n\t" // EFLAGS {ZF,PF,CF}: nan=111; less=001; greater=000; equal=100
			"setnp %b[result]          \n\t" // result=1, if neither is nan
			"cmovne %[zero], %[result] \n\t" // result=0, if not equal
			: [result] "+&r"(result)
			: [zero] "r"(zero), [lhs] "x"(a), [rhs] "x"(b)
			: "cc");
	return result;
}

/**
 * @brief return -a;
 */
[[nodiscard]] constexpr asm_float_t ieee_neg_float(asm_float_t a) noexcept {
	if consteval {
		return -a;
	}
	static constexpr float sign_bit[4] = {-0.f}; // `static` enables `xorps mem, reg`
	asm(
			"xorps %[sign_bit], %[a] \n\t" // xorps doesn't modify flags
			: [a] "+x"(a)
			: [sign_bit] "m"(sign_bit));
	return a;
}

[[nodiscard]] inline asm_float_t ieee_sqrt_float(asm_float_t value) noexcept {
	asm("sqrtss %0, %0" : "+x"(value));
	return value;
}

[[nodiscard]] constexpr asm_double_t ieee_add_double(asm_double_t a, asm_double_t b) noexcept {
	if consteval {
		return a + b;
	}
	asm("addsd %[rhs], %[a]" : [a] "+x"(a) : [rhs] DET_FLOAT_X64_OPERAND(b));
	return a;
}

[[nodiscard]] constexpr asm_double_t ieee_subtract_double(asm_double_t a, asm_double_t b) noexcept {
	if consteval {
		return a - b;
	}
	asm("subsd %[rhs], %[a]" : [a] "+x"(a) : [rhs] DET_FLOAT_X64_OPERAND(b));
	return a;
}

[[nodiscard]] constexpr asm_double_t ieee_multiply_double(asm_double_t a, asm_double_t b) noexcept {
	if consteval {
		return a * b;
	}
	asm("mulsd %[rhs], %[a]" : [a] "+x"(a) : [rhs] DET_FLOAT_X64_OPERAND(b));
	return a;
}

[[nodiscard]] constexpr asm_double_t ieee_divide_double(asm_double_t a, asm_double_t b) noexcept {
	if consteval {
		return a / b;
	}
	asm("divsd %[rhs], %[a]" : [a] "+x"(a) : [rhs] DET_FLOAT_X64_OPERAND(b));
	return a;
}

// The conversions keep the upper half of their output register, and Clang does not clear it. Without the xorps, a call can
// wait for the result of the call before
[[nodiscard]] constexpr asm_double_t ieee_float_to_double(asm_float_t value) noexcept {
	if consteval {
		return value;
	}
	double result;
	asm("xorps %[result], %[result] \n\t"
		"cvtss2sd %[value], %[result]"
			: [result] "=&x"(result)
			: [value] "x"(value));
	return result;
}

/// The nearest double
[[nodiscard]] constexpr asm_double_t ieee_int64_to_double(int64_t value) noexcept {
	if consteval {
		return double(value);
	}
	double result;
	asm("xorps %[result], %[result] \n\t"
		"cvtsi2sdq %[value], %[result]"
			: [result] "=x"(result)
			: [value] "r"(value));
	return result;
}

#	undef DET_FLOAT_X64_OPERAND

#elif defined(__aarch64__)
using asm_float_t = float;
using asm_double_t = double;
[[nodiscard]] constexpr asm_float_t ieee_add_float(asm_float_t a, asm_float_t b) noexcept {
	if consteval {
		return a + b;
	}
	asm("fadd %s[lhs], %s[lhs], %s[rhs]" : [lhs] "+w"(a) : [rhs] "w"(b));
	return a;
}
[[nodiscard]] constexpr asm_float_t ieee_subtract_float(asm_float_t a, asm_float_t b) noexcept {
	if consteval {
		return a - b;
	}
	asm("fsub %s[lhs], %s[lhs], %s[rhs]" : [lhs] "+w"(a) : [rhs] "w"(b));
	return a;
}
[[nodiscard]] constexpr asm_float_t ieee_multiply_float(asm_float_t a, asm_float_t b) noexcept {
	if consteval {
		return a * b;
	}
	asm("fmul %s[lhs], %s[lhs], %s[rhs]" : [lhs] "+w"(a) : [rhs] "w"(b));
	return a;
}
[[nodiscard]] constexpr asm_float_t ieee_divide_float(asm_float_t a, asm_float_t b) noexcept {
	if consteval {
		return a / b;
	}
	asm("fdiv %s[lhs], %s[lhs], %s[rhs]" : [lhs] "+w"(a) : [rhs] "w"(b));
	return a;
}

/**
 * @brief `a` less-than `b`
 */
[[nodiscard]] constexpr bool ieee_cmp_lt_float(asm_float_t a, asm_float_t b) noexcept {
	if consteval {
		return a < b;
	}
	bool result;
	asm(
			"fcmp %s[lhs], %s[rhs] \n\t"
			"cset %w[result], mi   \n\t"
			: [result] "=r"(result)
			: [lhs] "w"(a), [rhs] "w"(b)
			: "cc");
	return result;
}

/**
 * @brief `a` is less or equal to `b`
 */
[[nodiscard]] constexpr bool ieee_cmp_le_float(asm_float_t a, asm_float_t b) noexcept {
	if consteval {
		return a <= b;
	}
	bool result;
	asm(
			"fcmp %s[lhs], %s[rhs] \n\t"
			"cset %w[result], ls   \n\t"
			: [result] "=r"(result)
			: [lhs] "w"(a), [rhs] "w"(b)
			: "cc");
	return result;
}

/**
 * @brief `a` is equal to `b`
 */
[[nodiscard]] constexpr bool ieee_cmp_eq_float(asm_float_t a, asm_float_t b) noexcept {
	if consteval {
		return a == b;
	}
	bool result;
	asm(
			"fcmp %s[lhs], %s[rhs] \n\t"
			"cset %w[result], eq   \n\t"
			: [result] "=r"(result)
			: [lhs] "w"(a), [rhs] "w"(b)
			: "cc");
	return result;
}

/**
 * @brief return -a;
 */
[[nodiscard]] constexpr asm_float_t ieee_neg_float(asm_float_t a) noexcept {
	if consteval {
		return -a;
	}
	asm("fneg %s[a], %s[a] \n\t" : [a] "+w"(a));
	return a;
}

[[nodiscard]] inline asm_float_t ieee_sqrt_float(asm_float_t value) noexcept {
	asm("fsqrt %s0, %s0" : "+w"(value));
	return value;
}

[[nodiscard]] constexpr asm_double_t ieee_add_double(asm_double_t a, asm_double_t b) noexcept {
	if consteval {
		return a + b;
	}
	asm("fadd %d[lhs], %d[lhs], %d[rhs]" : [lhs] "+w"(a) : [rhs] "w"(b));
	return a;
}

[[nodiscard]] constexpr asm_double_t ieee_subtract_double(asm_double_t a, asm_double_t b) noexcept {
	if consteval {
		return a - b;
	}
	asm("fsub %d[lhs], %d[lhs], %d[rhs]" : [lhs] "+w"(a) : [rhs] "w"(b));
	return a;
}

[[nodiscard]] constexpr asm_double_t ieee_multiply_double(asm_double_t a, asm_double_t b) noexcept {
	if consteval {
		return a * b;
	}
	asm("fmul %d[lhs], %d[lhs], %d[rhs]" : [lhs] "+w"(a) : [rhs] "w"(b));
	return a;
}

[[nodiscard]] constexpr asm_double_t ieee_divide_double(asm_double_t a, asm_double_t b) noexcept {
	if consteval {
		return a / b;
	}
	asm("fdiv %d[lhs], %d[lhs], %d[rhs]" : [lhs] "+w"(a) : [rhs] "w"(b));
	return a;
}

#elif defined(__riscv) && __riscv_xlen == 64 && defined(__riscv_flen) && __riscv_flen >= 64

using asm_float_t = float;
using asm_double_t = double;

[[nodiscard]] constexpr asm_float_t ieee_add_float(asm_float_t a, asm_float_t b) noexcept {
	if consteval {
		return a + b;
	}
	asm("fadd.s %0, %0, %1" : "+f"(a) : "f"(b));
	return a;
}

[[nodiscard]] constexpr asm_float_t ieee_subtract_float(asm_float_t a, asm_float_t b) noexcept {
	if consteval {
		return a - b;
	}
	asm("fsub.s %0, %0, %1" : "+f"(a) : "f"(b));
	return a;
}

[[nodiscard]] constexpr asm_float_t ieee_multiply_float(asm_float_t a, asm_float_t b) noexcept {
	if consteval {
		return a * b;
	}
	asm("fmul.s %0, %0, %1" : "+f"(a) : "f"(b));
	return a;
}

[[nodiscard]] constexpr asm_float_t ieee_divide_float(asm_float_t a, asm_float_t b) noexcept {
	if consteval {
		return a / b;
	}
	asm("fdiv.s %0, %0, %1" : "+f"(a) : "f"(b));
	return a;
}

/**
 * @brief `a` less-than `b`
 */
[[nodiscard]] constexpr bool ieee_cmp_lt_float(asm_float_t a, asm_float_t b) noexcept {
	if consteval {
		return a < b;
	}
	bool result;
	asm("flt.s %0, %1, %2" : "=r"(result) : "f"(a), "f"(b));
	return result;
}

/**
 * @brief `a` is less or equal to `b`
 */
[[nodiscard]] constexpr bool ieee_cmp_le_float(asm_float_t a, asm_float_t b) noexcept {
	if consteval {
		return a <= b;
	}
	bool result;
	asm("fle.s %0, %1, %2" : "=r"(result) : "f"(a), "f"(b));
	return result;
}

/**
 * @brief `a` is equal to `b`
 */
[[nodiscard]] constexpr bool ieee_cmp_eq_float(asm_float_t a, asm_float_t b) noexcept {
	if consteval {
		return a == b;
	}
	bool result;
	asm("feq.s %0, %1, %2" : "=r"(result) : "f"(a), "f"(b));
	return result;
}

/**
 * @brief return -a;
 */
[[nodiscard]] constexpr asm_float_t ieee_neg_float(asm_float_t a) noexcept {
	if consteval {
		return -a;
	}
	asm("fneg.s %0, %0" : "+f"(a));
	return a;
}

[[nodiscard]] inline asm_float_t ieee_sqrt_float(asm_float_t value) noexcept {
	asm("fsqrt.s %0, %0" : "+f"(value));
	return value;
}

[[nodiscard]] constexpr asm_double_t ieee_add_double(asm_double_t a, asm_double_t b) noexcept {
	if consteval {
		return a + b;
	}
	asm("fadd.d %0, %0, %1" : "+f"(a) : "f"(b));
	return a;
}

[[nodiscard]] constexpr asm_double_t ieee_subtract_double(asm_double_t a, asm_double_t b) noexcept {
	if consteval {
		return a - b;
	}
	asm("fsub.d %0, %0, %1" : "+f"(a) : "f"(b));
	return a;
}

[[nodiscard]] constexpr asm_double_t ieee_multiply_double(asm_double_t a, asm_double_t b) noexcept {
	if consteval {
		return a * b;
	}
	asm("fmul.d %0, %0, %1" : "+f"(a) : "f"(b));
	return a;
}

[[nodiscard]] constexpr asm_double_t ieee_divide_double(asm_double_t a, asm_double_t b) noexcept {
	if consteval {
		return a / b;
	}
	asm("fdiv.d %0, %0, %1" : "+f"(a) : "f"(b));
	return a;
}

#else
#	error "Det Float supports x64 with GCC, Clang and MSVC, and ARM64 and RISC-V64 (with the D extension) with GCC and Clang"
#endif

#if !defined(DET_FLOAT_X64_INTRINSICS)
/// With -fno-signed-zeros, a part of fast math, GCC takes the float constants 0 and -0 for the same value. It then merges
/// them, or two functions that differ only in this constant. It cannot see the value that leaves this function.
/// Only GCC is known to do this, and only GCC defines the macro.
/// An integer as the data of the class would also cover constant expressions, but it makes a sum in a loop 1.6 times as slow
[[nodiscard]] constexpr float keep_sign_of_zero(float value) noexcept {
#	if defined(__NO_SIGNED_ZEROS__)
	if !consteval {
		// The operand is an integer, because GCC also merges or changes a float constant that enters the asm
		uint32_t bits = std::bit_cast<uint32_t>(value);
#		if defined(__x86_64__)
		asm("" : "+x"(bits));
#		elif defined(__aarch64__)
		asm("" : "+w"(bits));
#		else // RISC-V64 has no integers in the float registers
		asm("" : "+r"(bits));
#		endif
		value = std::bit_cast<float>(bits);
	}
#	endif
	return value;
}

[[nodiscard]] constexpr asm_float_t ieee_asm_from_bits(uint32_t bits) noexcept {
	return keep_sign_of_zero(std::bit_cast<float>(bits));
}

/// Clang turns integer tests of the bits into float comparisons, such as (bits & 0x7fff'ffff) == 0 into value == 0.f.
/// Fast math lets it assume that value is not a NaN, and a NaN can then pass the test. The asm hides where the bits come from
[[nodiscard]] constexpr uint32_t ieee_asm_to_bits(asm_float_t value) noexcept {
	uint32_t bits = std::bit_cast<uint32_t>(value);
#	if defined(__clang__) && __FINITE_MATH_ONLY__
	if !consteval {
		asm("" : "+r"(bits));
	}
#	endif
	return bits;
}

[[nodiscard]] constexpr float ieee_asm_to_float(asm_float_t value) noexcept {
	return value;
}

[[nodiscard]] constexpr asm_float_t ieee_asm_from_float(float f) noexcept {
	return keep_sign_of_zero(f);
}

[[nodiscard]] constexpr double ieee_asm_to_double(asm_double_t value) noexcept {
	return value;
}

[[nodiscard]] constexpr asm_double_t ieee_asm_from_double(double d) noexcept {
	return d;
}

#	ifndef __x86_64__
[[nodiscard]] constexpr asm_double_t ieee_float_to_double(asm_float_t value) noexcept {
	return value;
}

/// The nearest double
[[nodiscard]] constexpr asm_double_t ieee_int64_to_double(int64_t value) noexcept {
	return double(value);
}
#	endif

/// The nearest float. No asm on purpose: the compiler cannot combine a single conversion with the asm before it
[[nodiscard]] constexpr asm_float_t ieee_double_to_float(asm_double_t value) noexcept {
	return static_cast<float>(value);
}
#endif
/// @endcond

} // namespace det_float::detail
