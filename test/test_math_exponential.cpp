#include "test_helpers.hpp"

#include <det_float/math/exp.hpp>
#include <det_float/math/log.hpp>
#include <det_float/math/log10.hpp>

using namespace det_float::test;

// exp computes in double, and fast math removes its rounding steps
TEST_CASE("exp is accurate to 3 ulp" * doctest::skip(is_fast_math)) {
	check_ulp(det_float::exp<fp>, 3,
			{
					{0.001f, 1.0010005f},
					{0.5f, 1.6487213f},
					{1.f, 2.7182818f},
					{2.f, 7.3890561f},
					{10.f, 22026.466f},
					{50.f, 5.1847055e21f},
					{88.f, 1.6516363e38f},
					{-1.f, 0.36787944f},
					{-10.f, 4.539993e-05f},
					{-87.f, 1.6458114e-38f},
			});
	// Subnormal results have only a few bits, so 3 ulp would accept almost anything
	check_ulp(det_float::exp<fp>, 1, {{-100.f, 3.720076e-44f}, {-103.f, min_subnormal}});
}

TEST_CASE("exp gives exact results for zeros, infinities and NaN" * doctest::skip(is_fast_math)) {
	check_exact(det_float::exp<fp>,
			{
					{0.f, 1.f},
					{-0.f, 1.f},
					{min_subnormal, 1.f},
					{infinity, infinity},
					{-infinity, 0.f},
			});
	check_nan(det_float::exp<fp>, {quiet_nan});
}

TEST_CASE("log is accurate to 3 ulp away from 1") {
	check_ulp(det_float::log<fp>, 3,
			{
					{0.001f, -6.9077552f},
					{0.1f, -2.3025851f},
					{2.f, 0.69314718f},
					{2.7182817f, 0.99999997f},
					{3.f, 1.0986123f},
					{10.f, 2.3025851f},
					{1e10f, 23.025851f},
					{1e30f, 69.077553f},
					{1e-30f, -69.077553f},
					{max_finite, 88.722839f},
					{min_normal, -87.336545f},
					{min_subnormal, -103.27893f},
			});
}

TEST_CASE("log has a small absolute error near 1") {
	check_absolute(det_float::log<fp>, 2e-7,
			{
					{0.5f, -0.69314718f},
					{0.75f, -0.28768207f},
					{0x1.fffffep-1f, -0x1.000001p-24f},
					{0x1.000002p0f, 0x1.fffffep-24f},
					{1.5f, 0.40546511f},
			});
}

TEST_CASE("log10 is accurate to 1 ulp") {
	check_ulp(det_float::log10<fp>, 1,
			{
					{0.001f, -3.f},
					{0.1f, -1.f},
					{0.5f, -0.30103f},
					{0.75f, -0.12493874f},
					{1.5f, 0.17609126f},
					{2.f, 0.30103f},
					{3.f, 0.47712125f},
					{10.f, 1.f},
					{1000.f, 3.f},
					{1e10f, 10.f},
					{1e38f, 38.f},
					{1e-30f, -30.f},
					{max_finite, 38.531839f},
					{min_normal, -37.92978f},
					{min_subnormal, -44.853469f},
			});
}

TEST_CASE("log and log10 give exact results for 1 and infinity") {
	check_exact(det_float::log<fp>, {{1.f, 0.f}, {infinity, infinity}});
	check_exact(det_float::log10<fp>, {{1.f, 0.f}, {infinity, infinity}});
}

TEST_CASE("log10 of a zero is negative infinity") {
	check_exact(det_float::log10<fp>, {{0.f, -infinity}, {-0.f, -infinity}});
}

// log returns the infinity of std::numeric_limits, which Clang does not support with fast math
TEST_CASE("log of a zero is negative infinity" * doctest::skip(is_fast_math)) {
	check_exact(det_float::log<fp>, {{0.f, -infinity}, {-0.f, -infinity}});
}

TEST_CASE("log and log10 give NaN for negative numbers and NaN") {
	const auto check = [](auto function) { check_nan(function, {-min_subnormal, -1.f, -max_finite, -infinity, quiet_nan, -quiet_nan}); };
	check(det_float::log<fp>);
	check(det_float::log10<fp>);
}
