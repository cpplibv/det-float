// Project: det-float, File: test/test_math_ratio.cpp

#include "scan.hpp"

#include <det_float/math/decompose.hpp>

#include <cstdint>
#include <type_traits>

using namespace det_float::test;
using det_float::decompose;

namespace {
template <uint32_t bits>
concept can_decompose = requires { typename std::bool_constant<(void(decompose(fp::from_bits(bits))), true)>; };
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
