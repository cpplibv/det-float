#include "test_helpers.h"

#include <cstring>

using namespace sixit::dmath::test;

TEST_CASE("The traits describe the float class") {
	static_assert(traits::is_valid_fp);
	static_assert(traits::is_supported);
	static_assert(traits::is_deterministic);
	static_assert(!traits::is_fixed_point);
	static_assert(traits::significant_bit_count == 23);
	static_assert(traits::significand_mask == 0x007f'ffff);

	CHECK(std::strcmp(traits::display_name, "ieee_float_inline_asm") == 0);
	CHECK(bits_of(traits::to_fallback(fp(-1.5f))) == float_bits(-1.5f));
}

TEST_CASE("The bit casts keep every bit") {
	CHECK(traits::bit_cast_to_ieee_uint32(1.f) == 0x3f80'0000);
	CHECK(traits::bit_cast_to_ieee_uint32(to_fp(-0.f)) == 0x8000'0000);
	CHECK(bits_of(traits::bit_cast_from_ieee_uint32(0xc000'0000)) == float_bits(-2.f));

	for (const float_bits bits : {0x0000'0000_bits, 0x8000'0001_bits, 0x007f'ffff_bits, 0x7f7f'ffff_bits, 0xff80'0000_bits, 0x7fc1'2345_bits, 0xffff'ffff_bits})
		CHECK(traits::bit_cast_to_ieee_uint32(traits::bit_cast_from_ieee_uint32(bits.value)) == bits.value);
}

TEST_CASE("The traits classify every kind of float") {
	struct class_case {
		float_bits magnitude;
		bool is_nan;
		bool is_infinite;
		bool is_zero;
	};
	constexpr class_case cases[] = {
			{0x0000'0000_bits, false, false, true},
			{0x0000'0001_bits, false, false, false},
			{0x007f'ffff_bits, false, false, false},
			{0x0080'0000_bits, false, false, false},
			{0x3f80'0000_bits, false, false, false},
			{0x7f7f'ffff_bits, false, false, false},
			{0x7f80'0000_bits, false, true, false},
			{0x7f80'0001_bits, true, false, false},
			{0x7fc0'0000_bits, true, false, false},
			{0x7fff'ffff_bits, true, false, false},
	};
	for (const auto& [magnitude, is_nan, is_infinite, is_zero] : cases)
		for (const bool is_negative : {false, true}) {
			const fp value = to_fp(is_negative ? -magnitude : magnitude);
			CAPTURE(bits_of(value));
			CHECK(traits::isnan(value) == is_nan);
			CHECK(traits::isinf(value) == is_infinite);
			CHECK(traits::isfinite(value) == (!is_nan && !is_infinite));
			CHECK(traits::equal_to_zero(value) == is_zero);
			CHECK(traits::get_sign(value) == is_negative);
		}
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

TEST_CASE("set_exp replaces the exponent and keeps the sign and the fraction") {
	struct set_exp_case {
		float_bits value;
		int exponent;
		float_bits expected;
	};
	constexpr set_exp_case cases[] = {
			{1.5f, 3, 12.f},
			{-1.5f, -1, -0.75f},
			{-0.f, 0, -1.f},
			{max_subnormal, 127, max_finite},
			{1.f, -126, min_normal},
			{max_finite, -127, max_subnormal},
	};
	for (const auto& [value, exponent, expected] : cases) {
		CAPTURE(value);
		CAPTURE(exponent);
		fp actual = to_fp(value);
		CHECK(traits::set_exp(actual, exponent));
		CHECK(bits_of(actual) == expected);
	}
}

TEST_CASE("fp2int64 truncates toward zero") {
	CHECK(traits::fp2int64(0.f) == 0);
	CHECK(traits::fp2int64(to_fp(-0.f)) == 0);
	CHECK(traits::fp2int64(1.75f) == 1);
	CHECK(traits::fp2int64(-1.75f) == -1);
	CHECK(traits::fp2int64(to_fp(min_subnormal)) == 0);
	CHECK(traits::fp2int64(0x1.fffffep23f) == 16'777'215);
	CHECK(traits::fp2int64(0x1.fffffep62f) == INT64_C(0x7fff'ff80'0000'0000));
	CHECK(traits::fp2int64(-0x1p63f) == INT64_MIN);
}
