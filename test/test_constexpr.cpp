#include "test_helpers.hpp"

#include <det_float/math.hpp>

#include <array>
#include <concepts>
#include <limits>
#include <type_traits>
#include <utility>

// Constant evaluation uses the operators of float, and run-time code uses inline asm. Both must give the same bits.
// A NaN result is not a constant expression, and neither is an overflow in GCC, so the inputs avoid both

using namespace det_float::test;
using limits = std::numeric_limits<fp>;

namespace {
constexpr float_bits operands[] = {
		0.f, 0x1p-140f, 0x1p-126f, 0x1.111112p-20f, 0x1.fffffep-1f, 1.f, 0x1.000002p0f, 1.1f, 0x1.8p1f, 0x1.921fb6p1f, 0x1.fffffep23f, 0x1.345678p40f};
constexpr std::size_t signed_operand_count = 2 * std::size(operands);

/// The quotient of every operand and a divisor with a smaller exponent can overflow
constexpr int min_divisor_exponent = -80;

/// The odd indexes give the negated values
constexpr float_bits signed_value(const float_bits* values, std::size_t index) {
	const float_bits value = values[index / 2];
	return index % 2 == 0 ? value : -value;
}

template <std::size_t count>
consteval auto make_inputs(auto input_at) {
	return [&]<std::size_t... index>(std::index_sequence<index...>) {
		return std::array{input_at(index)...};
	}(std::make_index_sequence<count>());
}

/// Inputs for functions with one argument
template <std::size_t count>
consteval auto make_signed_inputs(const float_bits (&values)[count]) {
	return make_inputs<2 * count>([&](std::size_t index) { return input_pair{signed_value(values, index), 0.f}; });
}

constexpr auto operand_pairs = make_inputs<signed_operand_count * signed_operand_count>([](std::size_t index) {
	return input_pair{signed_value(operands, index / signed_operand_count), signed_value(operands, index % signed_operand_count)};
});
constexpr auto signed_operands = make_signed_inputs(operands);
constexpr auto fractions = make_signed_inputs({0.f, 0x1p-140f, 0x1p-30f, 0.25f, 0.3f, 0.499f, 0.5f, 0.7f, 0.999f, 1.f});
constexpr auto roundings = make_signed_inputs({0.f, 0x1p-140f, 0.3f, 0.5f, 0.7f, 1.f, 1.5f, 2.5f, 1000.75f, 0x1.fffffep22f, 0x1p30f});
/// Every quadrant, the float nearest to a multiple of pi/2, and the largest one
constexpr auto angles = make_signed_inputs({0.f, 0x1p-13f, 0.5f, 1.f, 2.f, 3.f, 4.f, 5.f, 6.f, 7.f, 100.f, 12345.678f, 0x1.8p28f, 0x4f78'a62b_bits, 0x6f79'be45_bits, max_finite});
constexpr auto exponents = make_signed_inputs({0.f, 0x1p-140f, 0.1f, 1.f, 5.5f, 20.f, 87.f});
constexpr input_pair positives[] = {{0x1p-140f, 0.f}, {0x1p-126f, 0.f}, {0.1f, 0.f}, {0.9f, 0.f}, {1.f, 0.f}, {1.1f, 0.f}, {2.f, 0.f}, {10.f, 0.f}, {0x1.fffffep127f, 0.f}};

constexpr fp from_bits(float_bits bits) {
	return fp::from_bits(bits.value);
}

constexpr uint32_t output_bits(fp value) {
	return bits_of(value).value;
}

constexpr uint32_t output_bits(std::integral auto value) {
	return uint32_t(value);
}

/// True when the compiler can evaluate function(std::integral_constant<uint32_t, bits>())
template <auto function, uint32_t bits>
constexpr bool is_constant_expression = requires { typename std::bool_constant<(void(function(std::integral_constant<uint32_t, bits>())), true)>; };

/// Compares the results that the compiler computes with the results of the running program
template <const auto& pairs, auto function>
void check_constant_results(const char* name) {
	CAPTURE(name);
	static constexpr auto constants = [] {
		std::array<uint32_t, std::size(pairs)> results = {};
		for (std::size_t index = 0; index < results.size(); ++index)
			results[index] = output_bits(function(from_bits(pairs[index].a), from_bits(pairs[index].b)));
		return results;
	}();

	for (std::size_t index = 0; index < constants.size(); ++index) {
		const auto& [a, b] = pairs[index];
		CAPTURE(a);
		CAPTURE(b);
		CHECK(float_bits(output_bits(function(to_fp(a), to_fp(b)))) == float_bits(constants[index]));
	}
}
} // namespace

TEST_CASE("The float class works in constant expressions") {
	static_assert(bits_of(fp(1.5f) + fp(2.25f)) == 3.75f);
	static_assert(bits_of(fp(0x1p24f) + fp(1.f)) == 0x1p24f);
	static_assert(bits_of(fp(1.5f) - fp(2.25f)) == -0.75f);
	static_assert(bits_of(fp(0x1.001p0f) * fp(0x1.001p0f)) == 0x1.002p0f);
	static_assert(bits_of(fp(1.f) / fp(3.f)) == 0x3eaa'aaab_bits);
	static_assert(bits_of(-fp(0.f)) == -0.f);
	static_assert(fp(1.f) < fp(2.f) && fp(1.f) <= fp(1.f) && fp(2.f) > fp(1.f) && fp(1.f) >= fp(1.f));
	static_assert(fp(0.f) == fp(-0.f) && fp(1.f) != fp(2.f));

	constexpr fp compound = [] {
		fp value = 3.f;
		value += 1.f;
		value *= 5.f;
		value -= 2.f;
		value /= 4.f;
		return value;
	}();
	static_assert(bits_of(compound) == 4.5f);

	static_assert(static_cast<int32_t>(fp(-1.75f)) == -1);
	static_assert(static_cast<int32_t>(fp(0x1p31f)) == INT32_MAX && static_cast<int32_t>(fp(-0x1p32f)) == INT32_MIN);
	static_assert(static_cast<uint8_t>(fp(-1.f)) == 0 && static_cast<int32_t>(from_bits(quiet_nan)) == 0);
	static_assert(fp::from_bits(0x3fc0'0000).to_bits() == 0x3fc0'0000);
}

TEST_CASE("std::numeric_limits gives the same bits at run time and in constant expressions") {
	struct limit_case {
		const char* name;
		fp (*function)() noexcept;
		uint32_t expected;
		uint32_t constant = function().to_bits();
	};
	constexpr limit_case cases[] = {
			{"min", limits::min, 0x0080'0000},
			{"lowest", limits::lowest, 0xff7f'ffff},
			{"max", limits::max, 0x7f7f'ffff},
			{"epsilon", limits::epsilon, 0x3400'0000},
			{"round_error", limits::round_error, 0x3f00'0000},
			{"infinity", limits::infinity, 0x7f80'0000},
			{"quiet_NaN", limits::quiet_NaN, 0x7fc0'0000},
			{"signaling_NaN", limits::signaling_NaN, 0x7fa0'0000},
			{"denorm_min", limits::denorm_min, 0x0000'0001},
	};
	for (const auto& [name, function, expected, constant] : cases) {
		CAPTURE(name);
		CHECK(float_bits(function().to_bits()) == float_bits(expected));
		CHECK(float_bits(constant) == float_bits(expected));
	}
}

TEST_CASE("A signaling NaN keeps its bits in constant expressions, or does not compile") {
	static_assert(fp::from_bits(0x7f80'0001).to_bits() == 0x7f80'0001 && fp::from_bits(0xffbf'ffff).to_bits() == 0xffbf'ffff);
	static_assert((-fp::from_bits(0x7fa0'0000)).to_bits() == 0xffa0'0000);
	static_assert(det_float::isnan(fp::from_bits(0x7fa0'0000)));

	constexpr auto to_float = []<uint32_t bits>(std::integral_constant<uint32_t, bits>) { return fp::from_bits(bits).to_float(); };
	static_assert(is_constant_expression<to_float, infinity.value> && is_constant_expression<to_float, quiet_nan.value>);
#if defined(_MSC_VER) && !defined(__clang__)
	// MSVC would make the signaling NaN quiet
	static_assert(!is_constant_expression<to_float, 0x7f80'0001> && !is_constant_expression<to_float, 0xffbf'ffff>);
#else
	static_assert(std::bit_cast<uint32_t>(limits::signaling_NaN().to_float()) == 0x7fa0'0000);
#endif
}

TEST_CASE("The classification and the traits work in constant expressions") {
	static_assert(det_float::isnan(from_bits(quiet_nan)) && !det_float::isnan(from_bits(infinity)));
	static_assert(det_float::isinf(from_bits(-infinity)) && !det_float::isinf(fp(1.f)));
	static_assert(det_float::isfinite(from_bits(max_finite)) && !det_float::isfinite(from_bits(infinity)));
	static_assert(det_float::signbit(fp(-0.f)) && traits::equal_to_zero(-0.f));
	static_assert(traits::get_exp(0.75f) == -1);
	static_assert(traits::get_mantissa(-1.5f) == -0xc0'0000);
}

TEST_CASE("Constant evaluation of an operation gives the bits of the run time") {
	check_constant_results<operand_pairs, [](fp a, fp b) { return a + b; }>("+");
	check_constant_results<operand_pairs, [](fp a, fp b) { return a - b; }>("-");
	check_constant_results<operand_pairs, [](fp a, fp b) { return a * b; }>("*");
	check_constant_results<operand_pairs, [](fp a, fp b) { return traits::get_exp(b) < min_divisor_exponent ? a : a / b; }>("/");
	check_constant_results<operand_pairs, [](fp a, fp) { return -a; }>("negation");
	check_constant_results<operand_pairs, [](fp a, fp) { return static_cast<int32_t>(a); }>("conversion to int32_t");
	check_constant_results<operand_pairs, [](fp a, fp) { return static_cast<uint32_t>(a); }>("conversion to uint32_t");
	check_constant_results<operand_pairs, [](fp a, fp b) { return int(a < b) | (a <= b) << 1 | (a == b) << 2 | (a != b) << 3 | (a >= b) << 4 | (a > b) << 5; }>("comparisons");
}

TEST_CASE("The math functions work in constant expressions") {
	// The run-time bits of the library, which can be a few ulp away from the correctly rounded result
	static_assert(bits_of(det_float::abs(fp(-1.5f))) == 1.5f);
	static_assert(bits_of(det_float::max(fp(1.f), fp(2.f))) == 2.f && bits_of(det_float::min(fp(1.f), fp(2.f))) == 1.f);
	static_assert(det_float::sign(fp(-3.f)) == -1 && det_float::isfinite(fp(1.f)));
	static_assert(bits_of(det_float::floor(fp(-1.5f))) == -2.f && bits_of(det_float::ceil(fp(-1.5f))) == -1.f);
	static_assert(bits_of(det_float::trunc(fp(-1.5f))) == -1.f && bits_of(det_float::round(fp(-1.5f))) == -2.f);
	static_assert(bits_of(det_float::fmod(fp(7.5f), fp(2.f))) == 1.5f);
	static_assert(bits_of(det_float::sqrt(fp(2.f))) == 0x3fb5'04f3_bits);
	static_assert(bits_of(det_float::exp(fp(1.f))) == 0x402d'f854_bits);
	static_assert(bits_of(det_float::log(fp(10.f))) == 0x4013'5d8d_bits);
	static_assert(bits_of(det_float::log10(fp(1000.f))) == 3.f);
	static_assert(bits_of(det_float::sin(fp(1.f))) == 0x1.aed548p-1f);
	static_assert(bits_of(det_float::cos(fp(1.f))) == 0x3f0a'5140_bits);
	static_assert(bits_of(det_float::tan(fp(1.f))) == 0x3fc7'5923_bits);
	static_assert(bits_of(det_float::sin(from_bits(max_finite))) == 0xbf05'99b3_bits);
	static_assert(bits_of(det_float::cos(from_bits(max_finite))) == 0x3f5a'5f96_bits);
	static_assert(bits_of(det_float::tan(from_bits(max_finite))) == 0xbf1c'9eca_bits);
	static_assert(bits_of(det_float::asin(fp(1.f))) == 0x3fc9'0fdb_bits);
	static_assert(bits_of(det_float::acos(fp(-1.f))) == 0x4049'0fda_bits);
	static_assert(bits_of(det_float::atan(fp(1.f))) == 0x3f49'0fdb_bits);
	static_assert(bits_of(det_float::atan2(fp(1.f), fp(-1.f))) == 0x4016'cbe4_bits);
}

TEST_CASE("Constant evaluation of a math function gives the bits of the run time") {
	check_constant_results<signed_operands, [](fp x, fp) { return det_float::abs(x); }>("abs");
	check_constant_results<signed_operands, [](fp x, fp) { return det_float::sign(x); }>("sign");
	check_constant_results<signed_operands, [](fp x, fp) { return det_float::isfinite(x); }>("isfinite");
	check_constant_results<operand_pairs, [](fp a, fp b) { return det_float::max(a, b); }>("max");
	check_constant_results<operand_pairs, [](fp a, fp b) { return det_float::min(a, b); }>("min");
	check_constant_results<operand_pairs, [](fp a, fp b) { return traits::equal_to_zero(b) ? a : det_float::fmod(a, b); }>("fmod");
	check_constant_results<roundings, [](fp x, fp) { return det_float::floor(x); }>("floor");
	check_constant_results<roundings, [](fp x, fp) { return det_float::trunc(x); }>("trunc");
	check_constant_results<roundings, [](fp x, fp) { return det_float::round(x); }>("round");
	check_constant_results<positives, [](fp x, fp) { return det_float::sqrt(x); }>("sqrt");
	check_constant_results<positives, [](fp x, fp) { return det_float::log(x); }>("log");
	check_constant_results<positives, [](fp x, fp) { return det_float::log10(x); }>("log10");
	check_constant_results<angles, [](fp x, fp) { return det_float::sin(x); }>("sin");
	check_constant_results<angles, [](fp x, fp) { return det_float::cos(x); }>("cos");
	check_constant_results<angles, [](fp x, fp) { return det_float::tan(x); }>("tan");
	check_constant_results<fractions, [](fp x, fp) { return det_float::asin(x); }>("asin");
	check_constant_results<fractions, [](fp x, fp) { return det_float::acos(x); }>("acos");
	check_constant_results<signed_operands, [](fp x, fp) { return det_float::atan(x); }>("atan");
	check_constant_results<operand_pairs, [](fp y, fp x) { return traits::get_exp(x) < min_divisor_exponent ? y : det_float::atan2(y, x); }>("atan2");
}

// Known bugs of the library: at run time, fast math removes the rounding steps of exp and the sign of the zeros of ceil
TEST_CASE("Constant evaluation of exp and ceil gives the bits of the run time" * doctest::skip(is_fast_math)) {
	check_constant_results<exponents, [](fp x, fp) { return det_float::exp(x); }>("exp");
	check_constant_results<roundings, [](fp x, fp) { return det_float::ceil(x); }>("ceil");
}
