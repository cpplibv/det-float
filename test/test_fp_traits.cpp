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

TEST_CASE("get_exp gives the exponent without the bias") {
	struct exponent_case {
		float_bits value;
		int32_t exponent;
	};
	constexpr exponent_case cases[] = {
			{1.f, 0},
			{-1.5f, 0},
			{0.75f, -1},
			{0x1p23f, 23},
			{max_finite, 127},
			{min_normal, -126},
			{max_subnormal, -127},
			{-min_subnormal, -127},
			{0.f, -127},
			{-0.f, -127},
			{infinity, 128},
	};
	for (const auto& [value, exponent] : cases) {
		CAPTURE(value);
		CHECK(traits::get_exp(to_fp(value)) == exponent);
	}
}
