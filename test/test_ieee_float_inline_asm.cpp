#include "test_helpers.hpp"

#include <compare>
#include <concepts>
#include <cstdint>
#include <initializer_list>
#include <limits>
#include <type_traits>

using namespace det_float::test;

namespace {
fp add(fp a, fp b) { return a + b; }
fp subtract(fp a, fp b) { return a - b; }
fp multiply(fp a, fp b) { return a * b; }
fp divide(fp a, fp b) { return a / b; }

template <std::integral T>
struct integer_case {
	float_bits input;
	T expected;
};

template <std::integral T>
void check_integer(std::initializer_list<integer_case<T>> cases) {
	for (const auto& [input, expected] : cases) {
		CAPTURE(input);
		CHECK(static_cast<T>(to_fp(input)) == expected);
	}
}
} // namespace

TEST_CASE("The float class converts from and to float without a change of bits") {
	static_assert(std::is_convertible_v<float, fp>);
	static_assert(!std::is_convertible_v<fp, float>);
	static_assert(std::is_trivially_copyable_v<fp>);

	constexpr fp constant = 1.5f;
	CHECK(bits_of(constant) == 0x3fc0'0000_bits);
	CHECK(bits_of(fp()) == float_bits(0.f));
	CHECK(bits_of(fp(-1.5f)) == 0xbfc0'0000_bits);

	for (const float_bits bits : {0x0000'0001_bits, 0x807f'ffff_bits, 0x0080'0000_bits, 0xc049'0fdb_bits, 0x7f7f'ffff_bits, 0xff80'0000_bits, 0x7fc1'2345_bits})
		CHECK(bits_of(to_fp(bits)) == bits);
}

TEST_CASE("from_bits and to_bits keep every bit") {
	CHECK(fp(1.f).to_bits() == 0x3f80'0000);
	CHECK(to_fp(-0.f).to_bits() == 0x8000'0000);
	CHECK(bits_of(fp::from_bits(0xc000'0000)) == float_bits(-2.f));

	for (const float_bits bits : {0x0000'0000_bits, 0x8000'0001_bits, 0x007f'ffff_bits, 0x7f7f'ffff_bits, 0xff80'0000_bits, 0x7fc1'2345_bits, 0xffff'ffff_bits})
		CHECK(fp::from_bits(bits.value).to_bits() == bits.value);
}

TEST_CASE_TEMPLATE("std::numeric_limits describes an IEEE 754 binary32 number", T, fp, const fp, volatile fp, const volatile fp) {
	using limits = std::numeric_limits<T>;
	static_assert(limits::is_specialized && limits::is_signed && limits::is_bounded && limits::is_iec559);
	static_assert(!limits::is_integer && !limits::is_exact && !limits::is_modulo && !limits::traps);
	static_assert(limits::has_infinity && limits::has_quiet_NaN && limits::has_signaling_NaN);
	static_assert(limits::round_style == std::round_to_nearest);
	static_assert(limits::radix == 2 && limits::digits == 24 && limits::digits10 == 6 && limits::max_digits10 == 9);
	static_assert(limits::min_exponent == -125 && limits::max_exponent == 128);
	static_assert(limits::min_exponent10 == -37 && limits::max_exponent10 == 38);

	CHECK(bits_of(limits::max()) == max_finite);
	CHECK(bits_of(limits::lowest()) == -max_finite);
	// A pointer, because with fast math Clang warns about each direct call of a function with this name
	constexpr auto get_infinity = &limits::infinity;
	CHECK(bits_of(get_infinity()) == infinity);
}

TEST_CASE("The float class converts to integers only explicitly") {
	static_assert(std::is_constructible_v<int32_t, fp> && !std::is_convertible_v<fp, int32_t>);
	static_assert(!std::is_constructible_v<bool, fp>);
	static_assert(!std::is_constructible_v<float, fp>);
}

TEST_CASE_TEMPLATE("The conversion to an integer truncates and saturates", T, int8_t, uint8_t, int16_t, uint16_t, int32_t, uint32_t, int64_t, uint64_t) {
	using limits = std::numeric_limits<T>;
	check_integer<T>({
			{0.f, 0},
			{-0.f, 0},
			{min_subnormal, 0},
			{-min_subnormal, 0},
			{0x1.fffffep-1f, 0},
			{-0x1.fffffep-1f, 0},
			{1.f, 1},
			{2.75f, 2},
			{100.5f, 100},
			{0x1p64f, limits::max()},
			{max_finite, limits::max()},
			{-max_finite, limits::min()},
			{infinity, limits::max()},
			{-infinity, limits::min()},
			{quiet_nan, 0},
			{-quiet_nan, 0},
			{0x7f80'0001_bits, 0},
	});
}

TEST_CASE("The conversion to an integer is exact up to the limits of the type") {
	check_integer<int8_t>({{127.9f, 127}, {128.f, 127}, {-2.75f, -2}, {-128.f, -128}, {-128.9f, -128}, {-129.f, -128}});
	check_integer<uint8_t>({{255.9f, 255}, {256.f, 255}, {-1.f, 0}});
	check_integer<int32_t>({
			{0x1.fffffep30f, 2'147'483'520},
			{0x1p31f, INT32_MAX},
			{-0x1.fffffep30f, -2'147'483'520},
			{-0x1p31f, INT32_MIN},
			{-0x1.000002p31f, INT32_MIN},
	});
	check_integer<uint32_t>({{0x1p31f, 2'147'483'648}, {0x1.fffffep31f, 4'294'967'040}, {0x1p32f, UINT32_MAX}, {-1.f, 0}});
	check_integer<int64_t>({
			{0x1.fffffep62f, INT64_C(0x7fff'ff80'0000'0000)},
			{0x1p63f, INT64_MAX},
			{-0x1.fffffep62f, -INT64_C(0x7fff'ff80'0000'0000)},
			{-0x1p63f, INT64_MIN},
			{-0x1.000002p63f, INT64_MIN},
	});
	check_integer<uint64_t>({{0x1p63f, UINT64_C(0x8000'0000'0000'0000)}, {0x1.fffffep63f, UINT64_C(0xffff'ff00'0000'0000)}, {-1.f, 0}});
}

TEST_CASE("Arithmetic rounds to nearest with ties to even") {
	check_exact(add,
			{
					{1.5f, 2.25f, 3.75f},
					{0x1p24f, 1.f, 0x1p24f},
					{0x1p24f, 3.f, 0x1.000004p24f},
					{1.f, 0x1p-24f, 1.f},
					{1.f, 0x1.000002p-24f, 0x1.000002p0f},
					{0x1.000002p0f, 0x1p-24f, 0x1.000004p0f},
					{-0x1p24f, -1.f, -0x1p24f},
			});
	check_exact(subtract,
			{
					{1.5f, 2.25f, -0.75f},
					{1.f, 0x1p-25f, 1.f},
					{1.f, 0x1p-24f, 0x1.fffffep-1f},
			});
	check_exact(multiply,
			{
					{1.5f, -2.5f, -3.75f},
					{0x1.001p0f, 0x1.001p0f, 0x1.002p0f},
					{0x1.000002p0f, 1.5f, 0x1.800004p0f},
			});
	check_exact(divide,
			{
					{-7.5f, 2.5f, -3.f},
					{1.f, 3.f, 0x1.555556p-2f},
					{2.f, 3.f, 0x1.555556p-1f},
			});
}

TEST_CASE("Arithmetic handles zeros and infinities like IEEE 754") {
	check_exact(add,
			{
					{0.f, -0.f, 0.f},
					{-0.f, 0.f, 0.f},
					{-0.f, -0.f, -0.f},
					{1.f, -1.f, 0.f},
					{infinity, -1.f, infinity},
			});
	check_exact(subtract,
			{
					{0.f, 0.f, 0.f},
					{-0.f, 0.f, -0.f},
					{1.f, infinity, -infinity},
			});
	check_exact(multiply,
			{
					{0.f, -1.f, -0.f},
					{-0.f, -1.f, 0.f},
					{infinity, -2.f, -infinity},
			});
	check_exact(divide,
			{
					{1.f, 0.f, infinity},
					{1.f, -0.f, -infinity},
					{-1.f, infinity, -0.f},
					{0.f, -3.f, -0.f},
			});

	check_nan(add, {{infinity, -infinity}, {quiet_nan, 1.f}, {1.f, quiet_nan}});
	check_nan(subtract, {{infinity, infinity}, {quiet_nan, quiet_nan}, {1.f, quiet_nan}});
	check_nan(multiply, {{infinity, 0.f}, {quiet_nan, 0.f}, {0.f, quiet_nan}});
	check_nan(divide, {{0.f, 0.f}, {infinity, infinity}, {quiet_nan, 1.f}, {1.f, quiet_nan}});
}

TEST_CASE("Arithmetic overflows to infinity") {
	check_exact(add,
			{
					{max_finite, max_finite, infinity},
					{-max_finite, -max_finite, -infinity},
					{max_finite, 0x1p103f, infinity},
					{max_finite, 0x1.fffffep102f, max_finite},
			});
	check_exact(subtract, {{-max_finite, max_finite, -infinity}});
	check_exact(multiply, {{max_finite, 2.f, infinity}, {0x1p64f, -0x1p64f, -infinity}});
	check_exact(divide, {{max_finite, 0.5f, infinity}});
}

TEST_CASE("Arithmetic keeps subnormals") {
	check_exact(add,
			{
					{min_subnormal, min_subnormal, 2_bits},
					{max_subnormal, min_subnormal, min_normal},
			});
	check_exact(subtract,
			{
					{min_normal, min_subnormal, max_subnormal},
					{min_subnormal, 2_bits, -min_subnormal},
			});
	check_exact(multiply,
			{
					{min_normal, 0.5f, 0x0040'0000_bits},
					{min_subnormal, 0x1p23f, min_normal},
					{min_subnormal, 0.5f, 0.f},
					{3_bits, 0.5f, 2_bits},
					{-min_subnormal, 0.25f, -0.f},
			});
	check_exact(divide,
			{
					{min_normal, 0x1p23f, min_subnormal},
					{min_subnormal, min_subnormal, 1.f},
			});
}

TEST_CASE("A compound assignment gives the result of its operator") {
	const auto check = [](float_bits a_bits, float_bits b_bits) {
		const fp a = to_fp(a_bits);
		const fp b = to_fp(b_bits);
		fp value = a;
		CHECK(&(value += b) == &value);
		CHECK(bits_of(value) == bits_of(a + b));

		value = a;
		CHECK(&(value -= b) == &value);
		CHECK(bits_of(value) == bits_of(a - b));

		value = a;
		CHECK(&(value *= b) == &value);
		CHECK(bits_of(value) == bits_of(a * b));

		value = a;
		CHECK(&(value /= b) == &value);
		CHECK(bits_of(value) == bits_of(a / b));
	};
	check(1.f, 3.f);
	check(-0x1.921fb6p1f, 0x1.5bf0a8p1f);
	check(max_finite, 0.5f);
	check(min_subnormal, 7.f);
}

TEST_CASE("Unary minus flips only the sign bit") {
	for (const float_bits bits : {0x0000'0000_bits, 0x0000'0001_bits, 0x3f80'0000_bits, 0x7f7f'ffff_bits, 0x7f80'0000_bits, 0x7fc1'2345_bits}) {
		CHECK(bits_of(-to_fp(bits)) == float_bits(bits.value | 0x8000'0000));
		CHECK(bits_of(-to_fp(-bits)) == bits);
	}
}

TEST_CASE("Comparisons follow IEEE 754") {
	struct comparison_case {
		float_bits a;
		float_bits b;
		std::partial_ordering order;
	};
	constexpr auto less = std::partial_ordering::less;
	constexpr auto equal = std::partial_ordering::equivalent;
	constexpr auto greater = std::partial_ordering::greater;
	constexpr auto unordered = std::partial_ordering::unordered;

	constexpr comparison_case cases[] = {
			{1.f, 2.f, less},
			{-1.f, -2.f, greater},
			{-1.f, 1.f, less},
			{1.f, 1.f, equal},
			{1.f, 0x1.000002p0f, less},
			{0.f, -0.f, equal},
			{-0.f, 0.f, equal},
			{min_subnormal, 0.f, greater},
			{-min_subnormal, -0.f, less},
			{max_finite, infinity, less},
			{-infinity, -max_finite, less},
			{infinity, infinity, equal},
			{infinity, -infinity, greater},
			{quiet_nan, 1.f, unordered},
			{1.f, quiet_nan, unordered},
			{quiet_nan, infinity, unordered},
			{quiet_nan, quiet_nan, unordered},
	};
	for (const auto& [a_bits, b_bits, order] : cases) {
		CAPTURE(a_bits);
		CAPTURE(b_bits);
		const fp a = to_fp(a_bits);
		const fp b = to_fp(b_bits);
		CHECK((a < b) == (order == less));
		CHECK((a <= b) == (order == less || order == equal));
		CHECK((a == b) == (order == equal));
		CHECK((a != b) == (order != equal));
		CHECK((a > b) == (order == greater));
		CHECK((a >= b) == (order == greater || order == equal));
	}
}
