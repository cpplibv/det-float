// Project: det-float, File: test/test_math_exact.cpp

#include "test_helpers.hpp"

#include <det_float/math/abs.hpp>
#include <det_float/math/copysign.hpp>
#include <det_float/math/fmod.hpp>
#include <det_float/math/isfinite.hpp>
#include <det_float/math/isinf.hpp>
#include <det_float/math/isnan.hpp>
#include <det_float/math/max.hpp>
#include <det_float/math/min.hpp>
#include <det_float/math/sign.hpp>
#include <det_float/math/signbit.hpp>
#include <det_float/math/sqrt.hpp>

using namespace det_float::test;

TEST_CASE("abs clears the sign bit") {
	for (const float_bits bits : {0x0000'0000_bits, 0x0000'0001_bits, 0x3fc0'0000_bits, 0x7f7f'ffff_bits, 0x7f80'0000_bits, 0x7fc1'2345_bits}) {
		CHECK(bits_of(det_float::abs(to_fp(bits))) == bits);
		CHECK(bits_of(det_float::abs(to_fp(-bits))) == bits);
	}
}

TEST_CASE("copysign joins the magnitude of the first argument with the sign of the second") {
	// Zeros, subnormals, normals, infinity, a signaling NaN and quiet NaNs with a payload
	constexpr float_bits magnitudes[] = {
			0.f, min_subnormal, max_subnormal, min_normal, 1.5f, max_finite, infinity,
			0x7f80'0001_bits, quiet_nan, 0x7fc1'2345_bits, 0x7fff'ffff_bits};
	for (const float_bits magnitude : magnitudes)
		for (const float_bits sign : magnitudes)
			check_exact(det_float::copysign<fp>,
					{
							{magnitude, sign, magnitude},
							{magnitude, -sign, -magnitude},
							{-magnitude, sign, magnitude},
							{-magnitude, -sign, -magnitude},
					});

	static_assert(bits_of(det_float::copysign(fp(1.5f), fp(-0.f))) == -1.5f);
}

TEST_CASE("sign gives -1, 0 or 1, and 0 for NaN") {
	for (const float_bits positive : {min_subnormal, float_bits(0.5f), float_bits(3.f), max_finite, infinity}) {
		CHECK(det_float::sign(to_fp(positive)) == 1);
		CHECK(det_float::sign(to_fp(-positive)) == -1);
	}
	CHECK(det_float::sign(fp(0.f)) == 0);
	CHECK(det_float::sign(to_fp(-0.f)) == 0);
	CHECK(det_float::sign(to_fp(quiet_nan)) == 0);
}

TEST_CASE("isnan, isinf, isfinite and signbit classify every kind of float") {
	struct class_case {
		float_bits magnitude;
		bool is_nan;
		bool is_infinite;
	};
	constexpr class_case cases[] = {
			{0x0000'0000_bits, false, false},
			{0x0000'0001_bits, false, false},
			{0x007f'ffff_bits, false, false},
			{0x0080'0000_bits, false, false},
			{0x3f80'0000_bits, false, false},
			{0x7f7f'ffff_bits, false, false},
			{0x7f80'0000_bits, false, true},
			{0x7f80'0001_bits, true, false},
			{0x7fc0'0000_bits, true, false},
			{0x7fff'ffff_bits, true, false},
	};
	for (const auto& [magnitude, is_nan, is_infinite] : cases)
		for (const bool is_negative : {false, true}) {
			const fp value = to_fp(is_negative ? -magnitude : magnitude);
			CAPTURE(bits_of(value));
			CHECK(det_float::isnan(value) == is_nan);
			CHECK(det_float::isinf(value) == is_infinite);
			CHECK(det_float::isfinite(value) == (!is_nan && !is_infinite));
			CHECK(det_float::signbit(value) == is_negative);
		}
}

TEST_CASE("min and max order their arguments, with -0 below 0") {
	struct ordered_pair {
		float_bits lower;
		float_bits upper;
	};
	constexpr ordered_pair pairs[] = {
			{1.f, 2.f},
			{-2.f, -1.f},
			{-1.f, 1.f},
			{-0.f, 0.f},
			{0.f, min_subnormal},
			{max_finite, infinity},
			{-infinity, -max_finite},
			{3.f, 3.f},
	};
	for (const auto& [lower, upper] : pairs) {
		CAPTURE(lower);
		CAPTURE(upper);
		CHECK(bits_of(det_float::min(to_fp(lower), to_fp(upper))) == lower);
		CHECK(bits_of(det_float::min(to_fp(upper), to_fp(lower))) == lower);
		CHECK(bits_of(det_float::max(to_fp(lower), to_fp(upper))) == upper);
		CHECK(bits_of(det_float::max(to_fp(upper), to_fp(lower))) == upper);
	}
}

TEST_CASE("min and max ignore a single NaN") {
	for (const float_bits number : {float_bits(-1.f), float_bits(-0.f), infinity, -infinity})
		for (const float_bits nan : {quiet_nan, -quiet_nan}) {
			CHECK(bits_of(det_float::min(to_fp(number), to_fp(nan))) == number);
			CHECK(bits_of(det_float::min(to_fp(nan), to_fp(number))) == number);
			CHECK(bits_of(det_float::max(to_fp(number), to_fp(nan))) == number);
			CHECK(bits_of(det_float::max(to_fp(nan), to_fp(number))) == number);
		}
	check_nan(det_float::min<fp>, {{quiet_nan, quiet_nan}});
	check_nan(det_float::max<fp>, {{quiet_nan, quiet_nan}});
}

TEST_CASE("sqrt gives the exact root of squares and special values") {
	check_exact(det_float::sqrt<fp>,
			{
					{0.f, 0.f},
					{-0.f, -0.f},
					{1.f, 1.f},
					{4.f, 2.f},
					{2.25f, 1.5f},
					{0x1p-126f, 0x1p-63f},
					{0x1p126f, 0x1p63f},
					{16769025.f, 4095.f},
					{0x0000'0008_bits, 0x1p-73f},
					{infinity, infinity},
			});
	check_nan(det_float::sqrt<fp>, {-1.f, -min_subnormal, -infinity, quiet_nan});
}

TEST_CASE("sqrt rounds to the nearest float") {
	// A prime, so the samples cover every exponent with varied fractions
	constexpr uint32_t sample_distance = 1'000'003;

	for (uint32_t bits = 1; bits < infinity.value; bits += sample_distance) {
		const float_bits input(bits);
		CAPTURE(input);
		const float_bits root = bits_of(det_float::sqrt(to_fp(input)));
		CAPTURE(root);
		REQUIRE(root.value > 0);
		REQUIRE(root.value < infinity.value);

		const auto to_double = [](uint32_t value) { return double(std::bit_cast<float>(value)); };
		// The midpoints to the neighbors have 25 bits, so double holds their squares exactly
		const auto square_of_midpoint = [&](uint32_t lower) {
			const double midpoint = (to_double(lower) + to_double(lower + 1)) / 2;
			return midpoint * midpoint;
		};
		CHECK(square_of_midpoint(root.value - 1) < to_double(bits));
		CHECK(to_double(bits) < square_of_midpoint(root.value));
	}
}

TEST_CASE("fmod gives the exact remainder with the sign of the first argument") {
	check_exact(det_float::fmod<fp>,
			{
					{5.5f, 2.f, 1.5f},
					{-5.5f, 2.f, -1.5f},
					{5.5f, -2.f, 1.5f},
					{-5.5f, -2.f, -1.5f},
					{6.f, 3.f, 0.f},
					{-6.f, 3.f, -0.f},
					{3.f, 3.f, 0.f},
					{-3.f, 3.f, -0.f},
					{2.f, 3.f, 2.f},
					{0x1p24f, 3.f, 1.f},
					{0.f, 3.f, 0.f},
					{-0.f, 3.f, -0.f},
					{-1.5f, infinity, -1.5f},
					{max_finite, min_subnormal, 0.f},
					{min_normal, 3_bits, 2_bits},
					{7_bits, 4_bits, 3_bits},
			});
}

TEST_CASE("fmod gives the same remainder as std::fmod") {
	// std::fmod is exact too, so every bit must match
	constexpr float_bits magnitudes[] = {
			min_subnormal, 0x0000'1235_bits, max_subnormal, min_normal, 1e-20f, 0.1f,
			0.7f, 1.f, 3.f, 3.1415927f, 1234.567f, 1e10f, 1.7e30f, max_finite};
	for (const float_bits a : magnitudes)
		for (const float_bits b : magnitudes) {
			const float_bits expected = bits_of(std::fmod(to_fp(a).to_float(), to_fp(b).to_float()));
			check_exact(det_float::fmod<fp>, {{a, b, expected}, {-a, b, -expected}, {a, -b, expected}});
		}
}

TEST_CASE("fmod gives NaN for an infinite dividend, a zero divisor and a NaN") {
	check_nan(det_float::fmod<fp>,
			{
					{infinity, 1.f},
					{-infinity, infinity},
					{1.f, 0.f},
					{1.f, -0.f},
					{0.f, 0.f},
					{1.f, quiet_nan},
					{infinity, quiet_nan},
					{quiet_nan, quiet_nan},
					{quiet_nan, 5.f},
					{-quiet_nan, 5.f},
					{0x7f80'0001_bits, max_subnormal},
					{quiet_nan, infinity},
			});
}
