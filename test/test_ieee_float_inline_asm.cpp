#include "test_helpers.h"

#include <compare>
#include <type_traits>

using namespace sixit::dmath::test;

namespace {
fp add(fp a, fp b) { return a + b; }
fp subtract(fp a, fp b) { return a - b; }
fp multiply(fp a, fp b) { return a * b; }
fp divide(fp a, fp b) { return a / b; }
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

TEST_CASE("The rw alias converts between the float class and float") {
	using alias = sixit::rw::member_type_alias<fp>;
	static_assert(std::is_same_v<alias::value_type, fp>);
	static_assert(std::is_same_v<alias::alias_type, float>);

	CHECK(alias::value2alias(fp(-1.5f)) == -1.5f);
	CHECK(bits_of(alias::alias2value(-1.5f)) == float_bits(-1.5f));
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

TEST_CASE("The compiler does not merge or reorder operations") {
	const fp one = to_fp(1.f);

	SUBCASE("A product and a sum round separately") {
		// The exact square is 0x1.002001p0: only a fused operation keeps its last bit
		const fp a = to_fp(0x1.001p0f);
		const fp rounded_square = to_fp(0x1.002p0f);
		CHECK(bits_of(a * a - rounded_square) == float_bits(0.f));
		CHECK(bits_of(rounded_square - a * a) == float_bits(0.f));
		CHECK(bits_of(a * a + -rounded_square) == float_bits(0.f));

		fp sum = -rounded_square;
		sum += a * a;
		CHECK(bits_of(sum) == float_bits(0.f));
	}
	SUBCASE("A sum keeps its order") {
		const fp big = to_fp(0x1p24f);
		CHECK(bits_of(big + one - big) == float_bits(0.f));
		CHECK(bits_of((one + big) + -big) == float_bits(0.f));
	}
	SUBCASE("A division is not a multiplication by the reciprocal") {
		const fp five = to_fp(5.f);
		CHECK(bits_of(five / fp(3.f)) == 0x3fd5'5555_bits);
		CHECK(bits_of(five * (one / fp(3.f))) == 0x3fd5'5556_bits);
	}
	SUBCASE("Identities with special values are not simplified") {
		const fp infinite = to_fp(infinity);
		CHECK(traits::isnan(infinite - infinite));
		CHECK(traits::isnan(to_fp(quiet_nan) * fp(0.f)));
		CHECK(bits_of(to_fp(-0.f) + fp(0.f)) == float_bits(0.f));
	}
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
