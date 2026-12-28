// Project: det-float, File: test/test_ieee_float_inline_asm.cpp

#include "test_helpers.hpp"

#include <array>
#include <bit>
#include <compare>
#include <concepts>
#include <cstddef>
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

template <typename T>
concept fp_operand = requires(fp x, T y) {
	{ x + y } -> std::same_as<fp>;
	{ y + x } -> std::same_as<fp>;
	{ x - y } -> std::same_as<fp>;
	{ y - x } -> std::same_as<fp>;
	{ x * y } -> std::same_as<fp>;
	{ y * x } -> std::same_as<fp>;
	{ x / y } -> std::same_as<fp>;
	{ y / x } -> std::same_as<fp>;
	x += y, x -= y, x *= y, x /= y;
	x < y;
	y < x;
	x <= y;
	y <= x;
	x > y;
	y > x;
	x >= y;
	y >= x;
	x == y;
	y == x;
	x != y;
	y != x;
	{ true ? x : y } -> std::same_as<fp>;
};

/// The nearest float with ties to even, computed in integers
template <std::integral T>
constexpr float_bits nearest_float(T value) {
	const bool is_negative = std::signed_integral<T> && value < T(0);
	const uint64_t magnitude = is_negative ? 0 - uint64_t(value) : uint64_t(value);
	if (magnitude == 0)
		return 0_bits;

	const int exponent = std::bit_width(magnitude) - 1;
	uint64_t significand = magnitude << (63 - exponent) >> 40;
	if (exponent > 23) {
		const int dropped_bit_count = exponent - 23;
		const uint64_t half = uint64_t(1) << (dropped_bit_count - 1);
		const uint64_t rest = magnitude - (significand << dropped_bit_count);
		significand += rest > half || (rest == half && significand % 2 == 1);
	}
	// The highest bit of the significand adds 1 to the exponent, and so does a carry of the rounding
	const uint32_t bits = (uint32_t(exponent + 126) << 23) + uint32_t(significand);
	return float_bits(uint32_t(is_negative) << 31 | bits);
}

/// Each power of two, the ties next to it and below the next power, and the neighbors of all of these, with both signs.
/// A value that does not fit into T wraps around. This includes 0 and the limits of T
template <std::integral T>
constexpr auto integer_samples = [] {
	std::array<T, 64 * 4 * 3 * 2> samples = {};
	std::size_t count = 0;
	for (int exponent = 0; exponent < 64; ++exponent) {
		const uint64_t power = uint64_t(1) << exponent;
		const uint64_t half_ulp = power >> 24;
		for (const uint64_t center : {power, power + half_ulp, power + 3 * half_ulp, 2 * power - half_ulp})
			for (const uint64_t magnitude : {center - 1, center, center + 1}) {
				samples[count++] = T(magnitude);
				samples[count++] = T(0 - magnitude);
			}
	}
	return samples;
}();

/// A plain loop on purpose: the compiler can use other instructions for several conversions at once
template <typename Integers>
constexpr auto convert_all(const Integers& values) {
	std::array<uint32_t, std::tuple_size_v<Integers>> results = {};
	for (std::size_t i = 0; i < results.size(); ++i)
		results[i] = fp(values[i]).to_bits();
	return results;
}
} // namespace

TEST_CASE("The float class converts from and to float without a change of bits") {
	static_assert(std::is_convertible_v<float, fp>);
	static_assert(std::is_nothrow_constructible_v<fp, float> && std::is_nothrow_default_constructible_v<fp>);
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

TEST_CASE_TEMPLATE("The float class converts from every arithmetic type implicitly", T, bool, float, double, long double, char, char8_t, char16_t, char32_t, signed char, unsigned char, wchar_t, short, unsigned short, int, unsigned, long, unsigned long, long long, unsigned long long) {
	static_assert(std::is_nothrow_constructible_v<fp, T> && std::is_nothrow_convertible_v<T, fp> && fp_operand<T>);
	static_assert(bits_of(fp{T(0)}) == 0.f && bits_of(fp{T(1)}) == 1.f);
}

TEST_CASE("The float class rejects the types that do not convert to float") {
	enum class scoped { value };
	static_assert(!std::is_constructible_v<fp, scoped> && !std::is_constructible_v<fp, void*> && !std::is_constructible_v<fp, std::nullptr_t>);

	enum unscoped { three = 3 };
	CHECK(bits_of(fp(1.f) * three) == float_bits(3.f));
}

TEST_CASE("The conversion from double rounds to nearest with ties to even") {
	const auto check = [](double value, float_bits expected) {
		CAPTURE(value);
		const volatile double opaque = value;
		const fp implicit = opaque;
		CHECK(bits_of(implicit) == expected);
		CHECK(bits_of(fp(double(opaque))) == expected);
	};
	check(0.1, 0.1f);
	check(-0.1, -0.1f);
	check(0x1.000001p0, 1.f);           // A tie
	check(0x1.000003p0, 0x1.000004p0f); // A tie
	check(0x1.0000010000001p0, 0x1.000002p0f);
	check(0x1.fffffefffffffp127, max_finite);
	check(0x1.ffffffp127, infinity); // A tie
	check(-1e300, -infinity);
	check(0x1p-149, min_subnormal);
	check(0x1p-150, 0.f);               // A tie
	check(0x1.8p-149, 2_bits);          // A tie
	check(0x1.fffffep-127, min_normal); // A tie
	check(1e-300, 0.f);

	constexpr fp constant = 0.1;
	static_assert(bits_of(constant) == 0.1f);
}

TEST_CASE("An operand of another type converts to the float class first") {
	const fp x = to_fp(3.f);
	const volatile int two = 2;
	const volatile double tenth = 0.1;
	CHECK(bits_of(two * x) == float_bits(6.f));
	CHECK(bits_of(x - two) == float_bits(1.f));
	CHECK(bits_of(two - x) == float_bits(-1.f));
	CHECK(bits_of(two / x) == float_bits(0x1.555556p-1f));
	CHECK(bits_of(x * tenth) == bits_of(x * 0.1f));
	CHECK(two < x);
	CHECK(x > two);
	CHECK(to_fp(0.1f) == tenth);

	fp sum = x;
	sum += two;
	sum *= 0.5;
	CHECK(bits_of(sum) == float_bits(2.5f));
}

TEST_CASE("Increment, decrement and unary plus work like those of float") {
	fp x = to_fp(1.5f);
	CHECK(bits_of(x++) == float_bits(1.5f));
	CHECK(bits_of(x) == float_bits(2.5f));
	CHECK(&++x == &x);
	CHECK(bits_of(x) == float_bits(3.5f));
	CHECK(bits_of(x--) == float_bits(3.5f));
	CHECK(&--x == &x);
	CHECK(bits_of(x) == float_bits(1.5f));
	CHECK(bits_of(+to_fp(-0.f)) == -float_bits(0.f));
}

TEST_CASE_TEMPLATE("The conversion from an integer rounds to nearest with ties to even", T, int8_t, uint8_t, int16_t, uint16_t, int32_t, uint32_t, int64_t, uint64_t) {
	constexpr auto constant_results = convert_all(integer_samples<T>);
	// The compiler must not see the values, because it would convert them itself
	std::array<T, integer_samples<T>.size()> values;
	for (std::size_t i = 0; i < values.size(); ++i) {
		const volatile T opaque = integer_samples<T>[i];
		values[i] = opaque;
	}
	const auto results = convert_all(values);

	for (std::size_t i = 0; i < values.size(); ++i) {
		CAPTURE(values[i]);
		const float_bits expected = nearest_float(values[i]);
		CHECK(bits_of(fp(values[i])) == expected);
		CHECK(float_bits(results[i]) == expected);
		CHECK(float_bits(constant_results[i]) == expected);
		CHECK(static_cast<T>(fp(values[i])) == static_cast<T>(to_fp(expected)));
	}
}

TEST_CASE("The conversion from an integer gives known results") {
	const auto check = []<std::integral T>(T value, float_bits expected) {
		CAPTURE(value);
		const volatile T opaque = value;
		CHECK(bits_of(fp(T(opaque))) == expected);
		CHECK(nearest_float(value) == expected);
	};
	check(0, 0.f);
	check(-1, -1.f);
	check(INT8_MIN, -128.f);
	check(16'777'217, 0x1p24f);        // A tie
	check(16'777'219, 0x1.000004p24f); // A tie
	check(-16'777'217, -0x1p24f);
	check(INT32_MAX, 0x1p31f);
	check(INT32_MIN, -0x1p31f);
	check(UINT32_MAX, 0x1p32f);
	check(INT64_MAX, 0x1p63f);
	check(INT64_MIN, -0x1p63f);
	check(UINT64_MAX, 0x1p64f);
	check((INT64_C(1) << 53) + 1, 0x1p53f);
	// One above a tie. A conversion through double rounds to the tie first, and then down
	check((INT64_C(1) << 60) + (INT64_C(1) << 36) + 1, 0x1.000002p60f);
	check((UINT64_C(1) << 63) + (UINT64_C(1) << 39) + 1, 0x1.000002p63f);
	check((UINT64_C(1) << 63) + (UINT64_C(1) << 39), 0x1p63f);
}

TEST_CASE_TEMPLATE("The float class converts to other types only explicitly", T, bool, float, double, long double, int8_t, uint8_t, int32_t, uint32_t, int64_t, uint64_t) {
	static_assert(std::is_nothrow_constructible_v<T, fp> && !std::is_convertible_v<fp, T>);
	static_assert(static_cast<T>(fp(1.f)) == T(1));
}

TEST_CASE("The conversion to a floating point type is exact") {
	for (const float_bits bits : {0x8000'0000_bits, min_subnormal, -max_subnormal, float_bits(0.1f), max_finite, -infinity}) {
		CHECK(float_bits(std::bit_cast<uint32_t>(static_cast<float>(to_fp(bits)))) == bits);
		CHECK(bits_of(fp(static_cast<double>(to_fp(bits)))) == bits);
	}
}

TEST_CASE("The conversion to bool is false for both zeros only") {
	for (const float_bits bits : {0x0000'0000_bits, 0x8000'0000_bits})
		CHECK(!to_fp(bits));
	for (const float_bits bits : {min_subnormal, -min_subnormal, float_bits(1.f), infinity, quiet_nan, -quiet_nan})
		CHECK((to_fp(bits) ? true : false));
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
