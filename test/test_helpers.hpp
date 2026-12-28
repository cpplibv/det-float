// Project: det-float, File: test/test_helpers.hpp

#pragma once

#include <det_float/ieee_float_inline_asm.hpp>
#include <det_float/math/isfinite.hpp>
#include <det_float/math/isnan.hpp>

#include <doctest/doctest.h>

#include <bit>
#include <cmath>
#include <concepts>
#include <cstdint>
#include <cstdio>
#include <initializer_list>

namespace det_float::test {
using fp = ieee_float_inline_asm;
using traits = fp_traits<fp>;

/// True when the double functions and the infinity of std are not reliable. The library does not need them, but the tests
/// that compare with them skip themselves
#if defined(__FAST_MATH__) || (defined(__FINITE_MATH_ONLY__) && __FINITE_MATH_ONLY__) || defined(_M_FP_FAST)
constexpr bool is_fast_math = true;
#else
constexpr bool is_fast_math = false;
#endif

/// The bits of a float. The comparison tells 0 from -0, and a NaN is equal to the same NaN.
/// Fast math merges 0 with -0 and assumes that infinity and NaN do not occur, so the tests keep their data in this type
struct float_bits {
	uint32_t value;

	explicit constexpr float_bits(uint32_t bits) : value(bits) {}
	consteval float_bits(float number) : value(std::bit_cast<uint32_t>(number)) {}

	constexpr float_bits operator-() const { return float_bits(value ^ 0x8000'0000); }

	friend bool operator==(float_bits, float_bits) = default;
};

constexpr float_bits operator""_bits(unsigned long long bits) {
	return float_bits(uint32_t(bits));
}

inline doctest::String toString(float_bits bits) {
	char text[40];
	std::snprintf(text, sizeof(text), "0x%08x (%.9g)", unsigned(bits.value), double(std::bit_cast<float>(bits.value)));
	return text;
}

constexpr float_bits bits_of(fp value) {
	return float_bits(std::bit_cast<uint32_t>(value.to_float()));
}

inline fp to_fp(float_bits bits) {
	// The compiler must not see the value, because fast math changes constants such as -0
	const volatile uint32_t opaque = bits.value;
	return std::bit_cast<float>(uint32_t(opaque));
}

constexpr float_bits infinity = 0x7f80'0000_bits;
constexpr float_bits quiet_nan = 0x7fc0'0000_bits;
constexpr float_bits min_subnormal = 0x0000'0001_bits;
constexpr float_bits max_subnormal = 0x007f'ffff_bits;
constexpr float_bits min_normal = 0x0080'0000_bits;
constexpr float_bits max_finite = 0x7f7f'ffff_bits;

/// Number of steps between neighboring floats from a to b. The step from -0 to 0 also counts
constexpr uint32_t ulp_distance(float_bits a, float_bits b) {
	const auto position = [](float_bits bits) {
		const int64_t magnitude = bits.value & 0x7fff'ffff;
		return bits.value >> 31 ? -1 - magnitude : magnitude;
	};
	const int64_t distance = position(a) - position(b);
	return uint32_t(distance < 0 ? -distance : distance);
}

struct unary_case {
	float_bits input;
	float_bits expected;
};

struct binary_case {
	float_bits a;
	float_bits b;
	float_bits expected;
};

template <std::invocable<fp> Function>
void check_exact(Function function, std::initializer_list<unary_case> cases) {
	for (const auto& [input, expected] : cases) {
		CAPTURE(input);
		CHECK(bits_of(function(to_fp(input))) == expected);
	}
}

template <std::invocable<fp, fp> Function>
void check_exact(Function function, std::initializer_list<binary_case> cases) {
	for (const auto& [a, b, expected] : cases) {
		CAPTURE(a);
		CAPTURE(b);
		CHECK(bits_of(function(to_fp(a), to_fp(b))) == expected);
	}
}

/// The sign and the payload of a NaN result depend on the CPU, so any NaN passes
template <std::invocable<fp> Function>
void check_nan(Function function, std::initializer_list<float_bits> inputs) {
	for (const float_bits input : inputs) {
		CAPTURE(input);
		const fp actual = function(to_fp(input));
		CAPTURE(bits_of(actual));
		CHECK(det_float::isnan(actual));
	}
}

struct input_pair {
	float_bits a;
	float_bits b;
};

template <std::invocable<fp, fp> Function>
void check_nan(Function function, std::initializer_list<input_pair> inputs) {
	for (const auto& [a, b] : inputs) {
		CAPTURE(b);
		check_nan([&](fp first) { return function(first, to_fp(b)); }, {a});
	}
}

inline void check_ulp(float_bits actual, float_bits expected, uint32_t max_distance) {
	CAPTURE(actual);
	CAPTURE(expected);
	CHECK(ulp_distance(actual, expected) <= max_distance);
}

template <std::invocable<fp> Function>
void check_ulp(Function function, uint32_t max_distance, std::initializer_list<unary_case> cases) {
	for (const auto& [input, expected] : cases) {
		CAPTURE(input);
		check_ulp(bits_of(function(to_fp(input))), expected, max_distance);
	}
}

template <std::invocable<fp, fp> Function>
void check_ulp(Function function, uint32_t max_distance, std::initializer_list<binary_case> cases) {
	for (const auto& [a, b, expected] : cases) {
		CAPTURE(a);
		CAPTURE(b);
		check_ulp(bits_of(function(to_fp(a), to_fp(b))), expected, max_distance);
	}
}

/// For results near a zero of the function, where the ulp is much smaller than the rounding errors
template <std::invocable<fp> Function>
void check_absolute(Function function, double max_error, std::initializer_list<unary_case> cases) {
	for (const auto& [input, expected] : cases) {
		CAPTURE(input);
		const fp actual = function(to_fp(input));
		CAPTURE(bits_of(actual));
		CAPTURE(expected);
		// Fast math can accept a NaN in the comparison of the error
		REQUIRE(det_float::isfinite(actual));
		CHECK(std::fabs(double(actual.to_float()) - double(std::bit_cast<float>(expected.value))) <= max_error);
	}
}

/// Checks f(-x) == -f(x)
template <std::invocable<fp> Function>
void check_odd(Function function, std::initializer_list<float_bits> inputs) {
	for (const float_bits input : inputs)
		check_exact(function, {{-input, -bits_of(function(to_fp(input)))}});
}

/// Checks f(-x) == f(x)
template <std::invocable<fp> Function>
void check_even(Function function, std::initializer_list<float_bits> inputs) {
	for (const float_bits input : inputs)
		check_exact(function, {{-input, bits_of(function(to_fp(input)))}});
}
} // namespace det_float::test
