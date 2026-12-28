// Project: det-float, File: test/test_constexpr.cpp

#include "test_helpers.hpp"

#include <det_float/math.hpp>

#include <bit>
#include <cstdint>
#include <limits>
#include <type_traits>

// Constant evaluation uses the operators of float, and run-time code uses inline asm. test_determinism.cpp compares the
// results of both for a sample of inputs, and this file has the special cases

using namespace det_float::test;
using limits = std::numeric_limits<fp>;

namespace {
constexpr fp from_bits(float_bits bits) {
	return fp::from_bits(bits.value);
}

/// True when the compiler can evaluate function(std::integral_constant<uint32_t, bits>())
template <auto function, uint32_t bits>
constexpr bool is_constant_expression = requires { typename std::bool_constant<(void(function(std::integral_constant<uint32_t, bits>())), true)>; };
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
	// 0x6f79'be45 is the float nearest to a multiple of pi/2
	static_assert(bits_of(det_float::sin(from_bits(0x4f78'a62b_bits))) == 0x3c1e'8e65_bits);
	static_assert(bits_of(det_float::cos(from_bits(0x6f79'be45_bits))) == 0xb0dd'eea9_bits);
	static_assert(bits_of(det_float::tan(from_bits(0x6f79'be45_bits))) == 0xce13'a60e_bits);
	static_assert(bits_of(det_float::asin(fp(1.f))) == 0x3fc9'0fdb_bits);
	static_assert(bits_of(det_float::acos(fp(-1.f))) == 0x4049'0fda_bits);
	static_assert(bits_of(det_float::atan(fp(1.f))) == 0x3f49'0fdb_bits);
	static_assert(bits_of(det_float::atan2(fp(1.f), fp(-1.f))) == 0x4016'cbe4_bits);
}
