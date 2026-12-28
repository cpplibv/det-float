// Project: det-float, File: test/test_math_ratio.cpp

#include "scan.hpp"

#include <det_float/math/decompose.hpp>
#include <det_float/math/ratio.hpp>

#include <cstdint>
#include <type_traits>

using namespace det_float::test;
using det_float::decompose;
using det_float::from_ratio;
using det_float::to_ratio;

namespace {
/// Checks the ratio in a constant expression and at run time
template <auto numerator, auto denominator>
void check_ratio(float_bits expected) {
	constexpr fp constant = from_ratio<fp>(numerator, denominator);
	const volatile auto opaque_numerator = numerator;
	const volatile auto opaque_denominator = denominator;
	CAPTURE(numerator);
	CAPTURE(denominator);
	CHECK(bits_of(constant) == expected);
	CHECK(bits_of(from_ratio<fp>(auto(opaque_numerator), auto(opaque_denominator))) == expected);
}

template <typename N, typename D>
concept ratio_operands = requires(N numerator, D denominator) { from_ratio<fp>(numerator, denominator); };

template <int denominator>
concept valid_denominator = requires { typename std::bool_constant<(void(from_ratio<fp>(1, denominator)), true)>; };

template <uint32_t bits>
concept can_decompose = requires { typename std::bool_constant<(void(decompose(fp::from_bits(bits))), true)>; };

template <uint32_t bits>
concept has_ratio = requires { typename std::bool_constant<(void(to_ratio(fp::from_bits(bits))), true)>; };

template <auto value>
concept integer_has_ratio = requires { typename std::bool_constant<(void(to_ratio(value)), true)>; };
} // namespace

TEST_CASE("decompose gives the exact parts of every kind of float") {
	struct parts_case {
		float_bits value;
		int32_t mantissa;
		int32_t exponent;
		det_float::float_parts constant = decompose(fp::from_bits(value.value));
	};
	constexpr parts_case cases[] = {
			{1.f, 0x80'0000, -23},
			{-1.5f, -0xc0'0000, -23},
			{0.1f, 0xcc'cccd, -27},
			{0x1p23f, 0x80'0000, 0},
			{max_finite, 0xff'ffff, 104},
			{-max_finite, -0xff'ffff, 104},
			{min_normal, 0x80'0000, -149},
			{max_subnormal, 0x7f'ffff, -149},
			{-min_subnormal, -1, -149},
			{0.f, 0, -149},
			{-0.f, 0, -149},
	};
	for (const auto& [value, mantissa, exponent, constant] : cases) {
		CAPTURE(value);
		const auto parts = decompose(to_fp(value));
		CHECK(parts.mantissa == mantissa);
		CHECK(parts.exponent == exponent);
		CHECK(constant.mantissa == mantissa);
		CHECK(constant.exponent == exponent);
	}
}

TEST_CASE("decompose requires a finite value") {
	static_assert(can_decompose<max_finite.value> && can_decompose<(-max_finite).value>);
	static_assert(!can_decompose<infinity.value> && !can_decompose<(-infinity).value> && !can_decompose<quiet_nan.value>);
}

TEST_CASE("from_ratio gives the nearest float to a quotient") {
	check_ratio<1, 3>(0x1.555556p-2f);
	check_ratio<1, 10>(0.1f);
	check_ratio<-5, 2>(-2.5f);
	check_ratio<5, -2>(-2.5f);
	check_ratio<-5, -2>(2.5f);
	check_ratio<7u, INT64_C(-2)>(-3.5f);
	check_ratio<0, 7>(0.f);
	check_ratio<0, -7>(0.f);
}

TEST_CASE("from_ratio accepts the integers of the float class") {
	static_assert(noexcept(from_ratio<fp>(1, 1)));
	static_assert(ratio_operands<int8_t, uint64_t> && ratio_operands<unsigned long long, short>);
	static_assert(!ratio_operands<bool, int> && !ratio_operands<int, float>);
	static_assert(valid_denominator<-1> && !valid_denominator<0>);
}

TEST_CASE("from_ratio covers the limits of the 64-bit integers") {
	check_ratio<UINT64_MAX, 1>(0x1p64f);
	check_ratio<1, UINT64_MAX>(0x1p-64f);
	check_ratio<UINT64_MAX, UINT64_MAX>(1.f);
	check_ratio<INT64_MIN, 1>(-0x1p63f);
	check_ratio<1, INT64_MIN>(-0x1p-63f);
	check_ratio<INT64_MIN, INT64_MIN>(1.f);
	check_ratio<INT64_MIN, UINT64_MAX>(-0.5f);
	check_ratio<int8_t(INT8_MIN), int8_t(-1)>(128.f);
}

TEST_CASE("from_ratio rounds once, with ties to even") {
	constexpr int64_t p24 = INT64_C(1) << 24;
	check_ratio<p24 + 1, 1>(0x1p24f);
	check_ratio<p24 + 3, 1>(0x1.000004p24f);
	check_ratio<2 * p24 - 1, 1>(0x1p25f);
	// One above a tie. A quotient in double rounds to the tie first, and then down
	check_ratio<(INT64_C(1) << 54) + (INT64_C(1) << 30) + 1, 1>(0x1.000002p54f);

	// Only the rest of the division tells these from the tie
	constexpr int64_t p38 = INT64_C(1) << 38;
	check_ratio<(p24 + 1) * p38 + 1, p38>(0x1.000002p24f);
	check_ratio<(p24 + 1) * p38, p38>(0x1p24f);
	check_ratio<(p24 + 1) * p38 - 1, p38>(0x1p24f);

	// The estimate of the quotient is 2 too large
	check_ratio<UINT64_C(0x8000'0000'ffff'fffe), UINT64_C(0x8000'0000'ffff'ffff)>(1.f);
}

TEST_CASE("from_ratio gives the same result as the division and the conversion") {
	for (uint64_t i = 0; i < 100'000; ++i) {
		// IEEE 754 requires the nearest float for the quotient of two exact floats. The common factor makes the integers large
		const auto n = int64_t(mix(3 * i) >> 40) + 1;
		const auto d = int64_t(mix(3 * i + 1) >> 40) + 1;
		const auto factor = int64_t(mix(3 * i + 2) >> 25);
		const float_bits quotient = bits_of(fp(n) / fp(d));
		const auto integer = int64_t(mix(3 * i)) >> (i % 64);
		CAPTURE(n);
		CAPTURE(d);
		CAPTURE(factor);
		REQUIRE(bits_of(from_ratio<fp>(n, d)) == quotient);
		REQUIRE(bits_of(from_ratio<fp>(-n * factor, uint64_t(d * factor))) == -quotient);
		REQUIRE(bits_of(from_ratio<fp>(integer, 1)) == bits_of(fp(integer)));
	}
}

TEST_CASE("to_ratio gives the lowest terms") {
	struct ratio_case {
		float_bits value;
		int64_t numerator;
		uint64_t denominator;
		det_float::float_ratio constant = to_ratio(fp::from_bits(value.value));
	};
	constexpr uint64_t p63 = UINT64_C(1) << 63;
	constexpr ratio_case cases[] = {
			{0.f, 0, 1},
			{-0.f, 0, 1},
			{1.f, 1, 1},
			{-2.5f, -5, 2},
			{0.1f, 13'421'773, UINT64_C(1) << 27},
			{100.f, 100, 1},
			{0x1.fffffep23f, 0xff'ffff, 1},
			{0x1.fffffep22f, 0xff'ffff, 2},
			{0x1.fffffep62f, INT64_C(0x7fff'ff80'0000'0000), 1},
			{-0x1p63f, INT64_MIN, 1},
			// The smallest values that are exact with every fraction
			{0x1p-40f, 1, UINT64_C(1) << 40},
			{-0x1.fffffep-40f, -0xff'ffff, p63},
			// Smaller values round to a multiple of 2^-63
			{0x1.fffffep-41f, 1, UINT64_C(1) << 40},
			{0x1.000002p-41f, 1, UINT64_C(1) << 41},
			{0x1.000006p-41f, 0x20'0001, p63 >> 1},
			{0x1p-63f, 1, p63},
			{0x1.7ffffep-63f, 1, p63},
			{0x1.8p-63f, 1, p63 >> 1},
			{0x1.000002p-64f, 1, p63},
			{-0x1.000002p-64f, -1, p63},
			{0x1p-64f, 0, 1},
			{-min_subnormal, 0, 1},
	};
	for (const auto& [value, numerator, denominator, constant] : cases) {
		CAPTURE(value);
		const auto ratio = to_ratio(to_fp(value));
		CHECK(ratio.numerator == numerator);
		CHECK(ratio.denominator == denominator);
		CHECK(constant.numerator == numerator);
		CHECK(constant.denominator == denominator);
	}
}

TEST_CASE("to_ratio requires a value that fits an int64_t") {
	static_assert(has_ratio<float_bits(0x1.fffffep62f).value> && has_ratio<float_bits(-0x1p63f).value>);
	static_assert(!has_ratio<float_bits(0x1p63f).value> && !has_ratio<float_bits(-0x1.000002p63f).value>);
	static_assert(!has_ratio<infinity.value> && !has_ratio<quiet_nan.value>);
}

TEST_CASE("to_ratio gives an integer over 1") {
	const auto check = [](auto value, int64_t numerator) {
		const auto ratio = to_ratio(value);
		CHECK(ratio.numerator == numerator);
		CHECK(ratio.denominator == 1);
	};
	check(0, 0);
	check(int8_t(-5), -5);
	check(UINT32_MAX, INT64_C(0xffff'ffff));
	check(INT64_MIN, INT64_MIN);
	check(uint64_t(INT64_MAX), INT64_MAX);
	static_assert(noexcept(to_ratio(1)));
	static_assert(integer_has_ratio<INT64_MIN> && integer_has_ratio<uint64_t(INT64_MAX)>);
	static_assert(!integer_has_ratio<uint64_t(INT64_MAX) + 1> && !integer_has_ratio<UINT64_MAX>);
}

TEST_CASE("from_ratio reverses to_ratio") {
	// A prime, so the samples cover every exponent with varied fractions
	constexpr uint32_t sample_distance = 10'007;
	for (uint32_t bits = float_bits(0x1p-40f).value; bits < float_bits(0x1p63f).value; bits += sample_distance)
		for (const float_bits value : {float_bits(bits), -float_bits(bits)}) {
			CAPTURE(value);
			const auto [numerator, denominator] = to_ratio(to_fp(value));
			REQUIRE(bits_of(from_ratio<fp>(numerator, denominator)) == value);
		}
}
