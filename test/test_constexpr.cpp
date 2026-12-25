#include "test_helpers.h"

#include <array>
#include <concepts>
#include <utility>

// Constant evaluation uses the operators of float, and run-time code uses inline asm. Both must give the same bits.
// An infinite or NaN result of an operation is not a constant expression, so the inputs avoid them

using namespace sixit::dmath::test;

namespace {
constexpr float_bits operands[] = {
		0.f, 0x1p-140f, 0x1p-126f, 0x1.111112p-20f, 0x1.fffffep-1f, 1.f, 0x1.000002p0f, 1.1f, 0x1.8p1f, 0x1.921fb6p1f, 0x1.fffffep23f, 0x1.345678p40f};
constexpr std::size_t operand_count = std::size(operands);

/// The quotient of every operand and a divisor with a smaller exponent can overflow
constexpr int min_divisor_exponent = -80;

/// Every pair of operands, with both signs
constexpr auto operand_pairs = []<std::size_t... index>(std::index_sequence<index...>) {
	constexpr auto signed_operand = [](std::size_t signed_index) {
		const float_bits operand = operands[signed_index / 2];
		return signed_index % 2 == 0 ? operand : -operand;
	};
	constexpr std::size_t signed_count = 2 * operand_count;
	return std::array{input_pair{signed_operand(index / signed_count), signed_operand(index % signed_count)}...};
}(std::make_index_sequence<4 * operand_count * operand_count>());

constexpr fp from_bits(float_bits bits) {
	return traits::bit_cast_from_ieee_uint32(bits.value);
}

constexpr uint32_t output_bits(fp value) {
	return bits_of(value).value;
}

constexpr uint32_t output_bits(std::integral auto value) {
	return uint32_t(value);
}

/// Compares the results that the compiler computes with the results of the running program
template <const auto& pairs, auto function>
void check_constant_results() {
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

	using alias = sixit::rw::member_type_alias<fp>;
	static_assert(alias::value2alias(alias::alias2value(1.5f)) == 1.5f);
}

TEST_CASE("The traits work in constant expressions") {
	static_assert(traits::isnan(from_bits(quiet_nan)) && !traits::isnan(from_bits(infinity)));
	static_assert(traits::isinf(from_bits(-infinity)) && !traits::isinf(1.f));
	static_assert(traits::isfinite(from_bits(max_finite)) && !traits::isfinite(from_bits(infinity)));
	static_assert(traits::get_sign(-0.f) && traits::equal_to_zero(-0.f));
	static_assert(traits::get_exp(0.75f) == -1);
	static_assert(traits::get_mantissa(-1.5f) == -0xc0'0000);
	static_assert(traits::fp2int64(-1.75f) == -1);
	static_assert(bits_of(traits::to_fallback(1.5f)) == 1.5f);
	static_assert([] {
		fp value = 1.5f;
		return traits::set_exp(value, 3) && bits_of(value) == float_bits(12.f);
	}());
}

TEST_CASE("Constant evaluation of an operation gives the bits of the run time") {
	check_constant_results<operand_pairs, [](fp a, fp b) { return a + b; }>();
	check_constant_results<operand_pairs, [](fp a, fp b) { return a - b; }>();
	check_constant_results<operand_pairs, [](fp a, fp b) { return a * b; }>();
	check_constant_results<operand_pairs, [](fp a, fp b) { return traits::get_exp(b) < min_divisor_exponent ? a : a / b; }>();
	check_constant_results<operand_pairs, [](fp a, fp) { return -a; }>();
	check_constant_results<operand_pairs, [](fp a, fp b) { return (a < b) | (a <= b) << 1 | (a == b) << 2 | (a != b) << 3 | (a >= b) << 4 | (a > b) << 5; }>();
}
