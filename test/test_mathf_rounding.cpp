#include "test_helpers.h"

#include "sixit/dmath/mathf/ceil.h"
#include "sixit/dmath/mathf/floor.h"
#include "sixit/dmath/mathf/round.h"
#include "sixit/dmath/mathf/trunc.h"

using namespace sixit::dmath::test;
namespace mathf = sixit::dmath::mathf;

namespace {
struct rounding_case {
	float_bits input;
	float_bits floor;
	float_bits ceil;
	float_bits trunc;
	/// Ties go away from zero
	float_bits round;
};

void check_rounding(std::initializer_list<rounding_case> cases) {
	for (const auto& [input, floor, ceil, trunc, round] : cases) {
		CAPTURE(input);
		CHECK(bits_of(mathf::floor(to_fp(input))) == floor);
		CHECK(bits_of(mathf::ceil(to_fp(input))) == ceil);
		CHECK(bits_of(mathf::trunc(to_fp(input))) == trunc);
		CHECK(bits_of(mathf::round(to_fp(input))) == round);
	}
}
} // namespace

TEST_CASE("floor, ceil, trunc and round give the integer of their direction") {
	check_rounding({
			{1.25f, 1.f, 2.f, 1.f, 1.f},
			{1.75f, 1.f, 2.f, 1.f, 2.f},
			{-1.25f, -2.f, -1.f, -1.f, -1.f},
			{-1.75f, -2.f, -1.f, -1.f, -2.f},
			// Ties and a neighbor
			{1.5f, 1.f, 2.f, 1.f, 2.f},
			{2.5f, 2.f, 3.f, 2.f, 3.f},
			{-1.5f, -2.f, -1.f, -1.f, -2.f},
			{-2.5f, -3.f, -2.f, -2.f, -3.f},
			{0x1.3ffffep1f, 2.f, 3.f, 2.f, 2.f},
			// The last fractions below 2^23
			{4194304.5f, 4194304.f, 4194305.f, 4194304.f, 4194305.f},
			{8388606.5f, 8388606.f, 8388607.f, 8388606.f, 8388607.f},
			{8388607.5f, 8388607.f, 8388608.f, 8388607.f, 8388608.f},
			{-8388607.5f, -8388608.f, -8388607.f, -8388607.f, -8388608.f},
	});
}

// floor and ceil return zero constants, and GCC merges 0 with -0 with fast math
TEST_CASE("floor, ceil, trunc and round keep the sign of the argument in a zero" * doctest::skip(is_fast_math)) {
	check_rounding({
			{0.f, 0.f, 0.f, 0.f, 0.f},
			{-0.f, -0.f, -0.f, -0.f, -0.f},
			{min_subnormal, 0.f, 1.f, 0.f, 0.f},
			{-min_subnormal, -1.f, -0.f, -0.f, -0.f},
			{min_normal, 0.f, 1.f, 0.f, 0.f},
			{-min_normal, -1.f, -0.f, -0.f, -0.f},
			// A tie and its neighbors
			{0x1.fffffep-2f, 0.f, 1.f, 0.f, 0.f},
			{0.5f, 0.f, 1.f, 0.f, 1.f},
			{0x1.000002p-1f, 0.f, 1.f, 0.f, 1.f},
			{-0x1.fffffep-2f, -1.f, -0.f, -0.f, -0.f},
			{-0.5f, -1.f, -0.f, -0.f, -1.f},
			// The neighbors of 1 and -1
			{0x1.fffffep-1f, 0.f, 1.f, 0.f, 1.f},
			{-0x1.fffffep-1f, -1.f, -0.f, -0.f, -1.f},
	});
}

TEST_CASE("floor, ceil, trunc and round return values without a fraction unchanged") {
	constexpr float_bits magnitudes[] = {1.f, 2.f, 3.f, 8388607.f, 8388608.f, 8388609.f, 0x1p24f, 1e30f, max_finite, infinity, quiet_nan};
	for (const float_bits magnitude : magnitudes)
		for (const float_bits value : {magnitude, -magnitude})
			check_rounding({{value, value, value, value, value}});
}
