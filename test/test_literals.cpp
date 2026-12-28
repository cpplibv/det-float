// Project: det-float, File: test/test_literals.cpp

#include "test_helpers.hpp"

#include <det_float/literals.hpp>

#include <type_traits>

using namespace det_float::test;
using namespace det_float::literals;

// The compiler calculates every literal, so all checks are static
namespace {
template <long double value>
concept valid_literal = requires { typename std::bool_constant<(void(operator""_df(value)), true)>; };

template <unsigned long long value>
concept valid_integer_literal = requires { typename std::bool_constant<(void(operator""_df(value)), true)>; };
} // namespace

/// Checks that the literal is the same float as the literal of the compiler with the suffix f
#define CHECK_SAME_AS_FLOAT(literal) static_assert(bits_of(literal##_df) == literal##f)

TEST_CASE("A literal gives the nearest float") {
	static_assert(std::is_same_v<decltype(0.5_df), fp> && std::is_same_v<decltype(1_df), fp>);

	CHECK_SAME_AS_FLOAT(0.);
	CHECK_SAME_AS_FLOAT(.5);
	CHECK_SAME_AS_FLOAT(1.);
	CHECK_SAME_AS_FLOAT(0.1);
	CHECK_SAME_AS_FLOAT(3.14159265358979323846);
	CHECK_SAME_AS_FLOAT(1e10);
	CHECK_SAME_AS_FLOAT(0x1.921fb6p1);
	CHECK_SAME_AS_FLOAT(0x1.fffffefffp0);
	static_assert(bits_of(-0.1_df) == -0.1f);
}

TEST_CASE("A literal can be a subnormal or the largest float") {
	CHECK_SAME_AS_FLOAT(0x1p-126);
	CHECK_SAME_AS_FLOAT(0x1p-149);
	CHECK_SAME_AS_FLOAT(0x1.8p-148);
	CHECK_SAME_AS_FLOAT(1e-45);
	CHECK_SAME_AS_FLOAT(1.17549421e-38);
	CHECK_SAME_AS_FLOAT(3.4028235e38);
	static_assert(bits_of(0x1.0000000001p-150_df) == min_subnormal);
	static_assert(bits_of(0x1.fffffffp-127_df) == min_normal);
	static_assert(bits_of(0x1.fffffefffffp127_df) == max_finite);
}

TEST_CASE("A literal too close to the middle of two floats does not compile") {
	// The exact middle, and the nearest double on each side
	static_assert(!valid_literal<0x1.000001p0L>);
	static_assert(bits_of(0x1.0000010000001p0_df) == 0x3f80'0001_bits);
	static_assert(bits_of(0x1.000000fffffffp0_df) == 0x3f80'0000_bits);

	// The two floats have different exponents
	static_assert(!valid_literal<0x1.ffffffp0L> && !valid_literal<0x1.fffffep-127L>);
	static_assert(!valid_literal<16777217.L> && !valid_literal<16777219.L>);
	static_assert(!valid_literal<0x1.8p-149L> && !valid_literal<0x1.4p-148L>);

	// Rounds up with a long double of 113 bits, and down with one of 64 or 53 bits
	static_assert(!valid_literal<1.00000005960464477539062500001L>);

	// Rounds down, but up with a long double of 53 bits
	static_assert(!valid_literal<7.038531e-26L>);
	static_assert(bits_of(0x1.5c87fap-84_df) == 7.038531e-26f);
}

TEST_CASE("A literal that rounds to infinity or to 0 does not compile") {
	static_assert(valid_literal<1.5L> && valid_literal<0.L>);

	static_assert(valid_literal<0x1.fffffefffffp127L> && !valid_literal<0x1.ffffffp127L>);
	static_assert(valid_literal<3.4028235e38L> && !valid_literal<3.4028236e38L>);
	static_assert(!valid_literal<1e39L> && !valid_literal<1e300L>);

	static_assert(valid_literal<0x1.0000000001p-150L> && !valid_literal<0x1p-150L>);
	static_assert(valid_literal<7.1e-46L> && !valid_literal<7e-46L>);
	static_assert(!valid_literal<1e-60L> && !valid_literal<1e-300L>);
}

TEST_CASE("An integer literal must be exact") {
	static_assert(bits_of(0_df) == 0.f && bits_of(1_df) == 1.f && bits_of(-3_df) == -3.f);
	static_assert(bits_of(16'777'216_df) == 0x1p24f && bits_of(16'777'218_df) == 0x1.000002p24f);
	static_assert(bits_of(0x8000'0000'0000'0000_df) == 0x1p63f && bits_of(0xffff'ff00'0000'0000_df) == 0x1.fffffep63f);
	static_assert(bits_of(010_df) == 8.f && bits_of(0b101_df) == 5.f);

	static_assert(valid_integer_literal<0> && valid_integer_literal<16'777'215> && valid_integer_literal<33'554'430>);
	static_assert(!valid_integer_literal<16'777'217> && !valid_integer_literal<33'554'431>);
	static_assert(!valid_integer_literal<0xffff'ff80'0000'0000> && !valid_integer_literal<~0ull>);
}
