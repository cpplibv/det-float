// Project: det-float, File: test/test_fp_traits.cpp

#include "test_helpers.hpp"

using namespace det_float::test;

TEST_CASE("The traits describe the float class") {
	static_assert(traits::significant_bit_count == 23);
	static_assert(traits::exponent_bias == 127);
	static_assert(traits::sign_mask == 0x8000'0000);
	static_assert(traits::exponent_mask == 0x7f80'0000);
	static_assert(traits::significand_mask == 0x007f'ffff);
}

TEST_CASE("equal_to_zero accepts both zeros only") {
	for (const float_bits bits : {0x0000'0000_bits, 0x8000'0000_bits})
		CHECK(traits::equal_to_zero(to_fp(bits)));
	for (const float_bits bits : {min_subnormal, -min_subnormal, min_normal, float_bits(1.f), infinity, quiet_nan})
		CHECK_FALSE(traits::equal_to_zero(to_fp(bits)));
}

TEST_CASE("get_exp and get_mantissa split a float") {
	struct split_case {
		float_bits value;
		int32_t exponent;
		/// Includes the implicit bit of normal floats
		int32_t mantissa;
	};
	constexpr split_case cases[] = {
			{1.f, 0, 0x80'0000},
			{-1.5f, 0, -0xc0'0000},
			{0.75f, -1, 0xc0'0000},
			{0x1p23f, 23, 0x80'0000},
			{max_finite, 127, 0xff'ffff},
			{min_normal, -126, 0x80'0000},
			{max_subnormal, -127, 0x7f'ffff},
			{-min_subnormal, -127, -1},
			{0.f, -127, 0},
			{-0.f, -127, 0},
			{infinity, 128, 0x80'0000},
	};
	for (const auto& [value, exponent, mantissa] : cases) {
		CAPTURE(value);
		CHECK(traits::get_exp(to_fp(value)) == exponent);
		CHECK(traits::get_mantissa(to_fp(value)) == mantissa);
	}
}
