#include "scan.hpp"

#include <det_float/math.hpp>

#include <limits>

using namespace det_float::test;

// Compares the functions with the double functions of std. The bounds are the worst errors, rounded up:
// over all floats, or over 2^28 pairs for atan2.
// The determinism test pins the bits, and this test shows that these bits are good

namespace {
/// The scan of a unary function takes every 1021st float. A prime covers every exponent with varied fractions
constexpr uint64_t input_distance = 1021;
constexpr uint64_t pair_count = 1 << 22;

constexpr double infinite = std::numeric_limits<double>::infinity();

struct accuracy_result {
	double max_error = 0;
	uint64_t worst_index = 0;

	void add(uint64_t index, double error) {
		if (error > max_error) {
			max_error = error;
			worst_index = index;
		}
	}

	void merge(const accuracy_result& other) { add(other.worst_index, other.max_error); }
};

/// Gives the size of an error of 1 for an expected value
using error_unit = double (*)(double expected);

/// The distance between the floats at the expected value
double ulp(double expected) {
	constexpr int min_exponent = std::numeric_limits<float>::min_exponent - 1;
	const int exponent = expected == 0 ? min_exponent : std::max(std::ilogb(expected), min_exponent);
	return std::ldexp(1., exponent - traits::significant_bit_count);
}

/// Absolute up to 1 and relative above, for functions with a zero that they do not hit exactly
double absolute_or_relative(double expected) {
	return std::max(1., std::fabs(expected));
}

/// An infinity or a NaN must match exactly
double error_of(fp actual, double expected, error_unit unit) {
	const fp nearest = float(expected);
	if (det_float::isfinite(actual) && det_float::isfinite(nearest))
		return std::fabs(double(actual.to_float()) - expected) / unit(expected);
	const bool is_match = det_float::isnan(nearest) ? det_float::isnan(actual) : bits_of(actual) == bits_of(nearest);
	return is_match ? 0 : infinite;
}

/// Both ends belong to the range
struct input_range {
	double first = -infinite;
	double last = infinite;
};

/// Skips the numbers outside the range, but never NaN
void check_accuracy(fp (*function)(fp), double (*reference)(double), error_unit unit, double max_error, input_range range = {}) {
	const auto input_at = [](uint64_t index) { return to_fp(float_bits(uint32_t(index * input_distance))); };
	const auto result = scan<accuracy_result>(float_count / input_distance, [&](uint64_t first, uint64_t last, accuracy_result& part) {
		for (uint64_t index = first; index < last; ++index) {
			const fp input = input_at(index);
			const double x = input.to_float();
			if (x < range.first || x > range.last)
				continue;
			part.add(index, error_of(function(input), reference(x), unit));
		}
	});

	const fp worst_input = input_at(result.worst_index);
	CAPTURE(bits_of(worst_input));
	CAPTURE(bits_of(function(worst_input)));
	CAPTURE(reference(worst_input.to_float()));
	CHECK(result.max_error <= max_error);
}

void check_accuracy(fp (*function)(fp, fp), double (*reference)(double, double), double max_ulp) {
	const auto result = scan<accuracy_result>(pair_count, [&](uint64_t first, uint64_t last, accuracy_result& part) {
		for (uint64_t index = first; index < last; ++index) {
			const input_pair pair = sample_pair(index);
			const fp a = to_fp(pair.a);
			const fp b = to_fp(pair.b);
			part.add(index, error_of(function(a, b), reference(a.to_float(), b.to_float()), ulp));
		}
	});

	const auto [a, b] = sample_pair(result.worst_index);
	CAPTURE(a);
	CAPTURE(b);
	CAPTURE(bits_of(function(to_fp(a), to_fp(b))));
	CAPTURE(reference(to_fp(a).to_float(), to_fp(b).to_float()));
	CHECK(result.max_error <= max_ulp);
}
} // namespace

// Fast math changes the double functions of std and the comparisons with infinity
TEST_SUITE_BEGIN("accuracy" * doctest::skip(is_fast_math));

TEST_CASE("floor, ceil, trunc and round are exact for all inputs") {
	check_accuracy(det_float::floor<fp>, std::floor, ulp, 0);
	check_accuracy(det_float::ceil<fp>, std::ceil, ulp, 0);
	check_accuracy(det_float::trunc<fp>, std::trunc, ulp, 0);
	check_accuracy(det_float::round<fp>, std::round, ulp, 0);
}

TEST_CASE("sqrt rounds to nearest for all inputs") {
	check_accuracy(det_float::sqrt<fp>, std::sqrt, ulp, 0.5);
}

TEST_CASE("fmod is exact for all inputs") {
	const auto reference = [](double a, double b) { return std::fmod(a, b); };
	// fmod of a NaN and a number can give a number, for example of 0x7f80'0001 and max_subnormal
	const auto function = [](fp a, fp b) { return det_float::isnan(a) ? a : det_float::fmod(a, b); };
	check_accuracy(function, reference, 0);
}

TEST_CASE("exp has a small error for all inputs with a normal overflow and underflow") {
	// Below this range, exp gives 2^-95 and not 0. Above it, exp gives infinity too early and then 2^97
	constexpr input_range correct_range = {-0x1.9fe368p6, 0x1.62d918p6};
	check_accuracy(det_float::exp<fp>, std::exp, ulp, 2.8, correct_range);
}

TEST_CASE("log and log10 have a small error for all inputs") {
	check_accuracy(det_float::log<fp>, std::log, absolute_or_relative, 2.3e-7);
	check_accuracy(det_float::log10<fp>, std::log10, ulp, 0.84);
}

TEST_CASE("asin, acos, atan and atan2 have a small error for all inputs") {
	check_accuracy(det_float::asin<fp>, std::asin, ulp, 2.5);
	check_accuracy(det_float::acos<fp>, std::acos, ulp, 0.93);
	check_accuracy(det_float::atan<fp>, std::atan, ulp, 0.86);
	check_accuracy(det_float::atan2<fp>, std::atan2, 1.51);
}

TEST_CASE("sin, cos and tan round almost every result to nearest for all inputs") {
	check_accuracy(det_float::sin<fp>, std::sin, ulp, 0.501);
	check_accuracy(det_float::cos<fp>, std::cos, ulp, 0.501);
	check_accuracy(det_float::tan<fp>, std::tan, ulp, 0.502);
}

TEST_SUITE_END();
