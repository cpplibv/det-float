// Project: det-float, File: test/test_determinism.cpp

#include "scan.hpp"

#include <det_float/math.hpp>

#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <numeric>
#include <string>
#include <utility>

// Every build of this file must give the same pinned results, whatever the compiler, the flags and the CPU are.
// DET_FLOAT_BRUTE_FORCE selects the inputs: 0 for a small sample, 1 for every float or for 2^28 pairs

using namespace det_float::test;

namespace {
constexpr bool is_brute_force = DET_FLOAT_BRUTE_FORCE;
constexpr uint64_t sample_count = 1 << 16;
constexpr uint64_t brute_force_pair_count = 1 << 28;

/// The first inputs of the sample, which the compiler also calculates. For one argument, the first half has every exponent
constexpr std::size_t constant_sample_count = 1 << 13;
/// The inputs of one constant expression. Every compiler limits the number of steps in it
constexpr std::size_t constant_chunk_size = 64;

// Known bugs of the library. The marked tests must fail, so the fix of a bug also has to remove its mark.

/// GCC merges 0 and -0 with -fno-signed-zeros, a part of fast math. The class prevents this for the values that it makes at
/// run time. Only GCC defines the first macro
#if defined(__NO_SIGNED_ZEROS__) && defined(__OPTIMIZE__)
constexpr bool is_constant_zero_wrong = true;
#else
constexpr bool is_constant_zero_wrong = false;
#endif

/// The highest bits of the first input select a block: the sign and the high bits of the exponent
constexpr int block_bit_count = 3;
constexpr int block_shift = 32 - block_bit_count;
using checksums = std::array<uint32_t, 1 << block_bit_count>;

/// The sign and the payload of a NaN result depend on the CPU, so every NaN counts as the same output
constexpr uint64_t output_bits(fp value) {
	return det_float::isnan(value) ? quiet_nan.value : bits_of(value).value;
}

constexpr uint64_t output_bits(std::integral auto value) {
	return uint64_t(value);
}

struct checksum_result {
	checksums blocks = {};

	/// The sum does not depend on the order of the inputs
	void add(const input_pair& input, uint64_t output) {
		const uint64_t input_bits = uint64_t(input.a.value) << 32 | input.b.value;
		blocks[input.a.value >> block_shift] += uint32_t(mix(mix(input_bits) ^ output));
	}

	void merge(const checksum_result& other) {
		for (std::size_t block = 0; block < blocks.size(); ++block)
			blocks[block] += other.blocks[block];
	}
};

std::string to_hex(uint32_t value) {
	char text[16];
	std::snprintf(text, sizeof(text), "0x%04x'%04x", unsigned(value >> 16), unsigned(value & 0xffff));
	return text;
}

// Conditions that select the inputs of the constant expressions. An operation with a NaN result does not compile there,
// and neither does an overflow with GCC

constexpr auto is_any = [](fp, fp) { return true; };
constexpr auto is_number = [](fp a, fp b) { return !det_float::isnan(a) && !det_float::isnan(b); };
constexpr auto is_finite = [](fp a, fp b) { return det_float::isfinite(a) && det_float::isfinite(b); };
constexpr auto is_not_negative = [](fp x, fp) { return is_number(x, x) && x >= fp(0.f); };
constexpr auto is_positive = [](fp x, fp) { return is_number(x, x) && x > fp(0.f); };
constexpr auto is_fraction = [](fp x, fp) { return is_number(x, x) && det_float::abs(x) <= fp(1.f); };

/// An integer of any size, made from the bits of an input
constexpr uint64_t random_integer(fp input) {
	return mix(input.to_bits()) >> input.to_bits() % 64;
}

/// True when a result calculated in double rounds to a finite float
constexpr bool fits_float(double result) {
	constexpr double overflow_threshold = 0x1.ffffffp127;
	return -overflow_threshold < result && result < overflow_threshold;
}

struct constant_output {
	/// False for an input that the condition rejects
	bool is_constant = false;
	uint64_t bits = 0;
};

template <auto function, auto pair_at, auto condition, uint64_t first>
constexpr auto constant_outputs = [] {
	std::array<constant_output, constant_chunk_size> outputs;
	for (std::size_t index = 0; index < outputs.size(); ++index) {
		const input_pair pair = pair_at(first + index);
		const fp a = fp::from_bits(pair.a.value);
		const fp b = fp::from_bits(pair.b.value);
		if (condition(a, b))
			outputs[index] = {true, output_bits(function(a, b))};
	}
	return outputs;
}();

/// Compares the results that the compiler calculates with the results of the running program
template <auto function, auto pair_at, auto condition>
void check_constant_outputs() {
	static constexpr auto chunks = []<std::size_t... chunk>(std::index_sequence<chunk...>) {
		return std::array{constant_outputs<function, pair_at, condition, chunk * constant_chunk_size>...};
	}(std::make_index_sequence<constant_sample_count / constant_chunk_size>());

	for (uint64_t index = 0; index < constant_sample_count; ++index) {
		const constant_output& constant = chunks[index / constant_chunk_size][index % constant_chunk_size];
		if (!constant.is_constant)
			continue;
		const input_pair pair = pair_at(index);
		const uint64_t bits = output_bits(function(to_fp(pair.a), to_fp(pair.b)));
		if (bits != constant.bits) {
			CAPTURE(pair.a);
			CAPTURE(pair.b);
			FAIL_CHECK("The run time gives ", to_hex(uint32_t(bits)), ", but a constant expression gives ", to_hex(uint32_t(constant.bits)));
			return; // One input is enough, because a real difference affects many
		}
	}
}

/// The function is a template parameter, so the compiler can inline it like in the code of a user
template <std::invocable<fp, fp> auto function, std::invocable<uint64_t> auto pair_at, std::predicate<fp, fp> auto condition>
void check(uint64_t count, uint32_t sample_checksum, const checksums& block_checksums) {
	const auto result = scan<checksum_result>(count, [](uint64_t first, uint64_t last, checksum_result& part) {
		for (uint64_t index = first; index < last; ++index) {
			const input_pair pair = pair_at(index);
			part.add(pair, output_bits(function(to_fp(pair.a), to_fp(pair.b))));
		}
	});

	if constexpr (is_brute_force) {
		std::string actual;
		std::string differences;
		for (std::size_t block = 0; block < block_checksums.size(); ++block) {
			actual += (block == 0 ? "" : ", ") + to_hex(result.blocks[block]);
			if (result.blocks[block] != block_checksums[block]) {
				const uint32_t first_input = uint32_t(block) << block_shift;
				const uint32_t last_input = first_input + ((1u << block_shift) - 1);
				differences += "\n  " + to_hex(first_input) + " to " + to_hex(last_input);
			}
		}
		CHECK_MESSAGE(differences.empty(), "The checksums are {", actual, "}\nOutputs differ where the bits of the first input are:", differences);
	} else {
		const uint32_t actual = std::accumulate(result.blocks.begin(), result.blocks.end(), 0u);
		CHECK_MESSAGE((actual == sample_checksum), "The checksum of the sample is ", to_hex(actual));
		check_constant_outputs<function, pair_at, condition>();
	}
}

template <std::invocable<fp> auto function, std::predicate<fp, fp> auto condition = is_number>
void check_unary(uint32_t sample_checksum, const checksums& block_checksums) {
	constexpr auto pair_at = [](uint64_t index) {
		return input_pair{is_brute_force ? float_bits(uint32_t(index)) : sample_input(index), 0_bits};
	};
	check<[](fp x, fp) { return function(x); }, pair_at, condition>(is_brute_force ? float_count : sample_count, sample_checksum, block_checksums);
}

/// There are too many pairs to check all of them, so the brute force is a big sample
template <std::invocable<fp, fp> auto function, std::predicate<fp, fp> auto condition = is_number>
void check_binary(uint32_t sample_checksum, const checksums& block_checksums) {
	check<function, sample_pair, condition>(is_brute_force ? brute_force_pair_count : sample_count, sample_checksum, block_checksums);
}
} // namespace

// The checksums of single operations cannot show this, and only the variants with FMA or fast math tempt the compiler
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
	SUBCASE("The intermediate type rounds a product and a sum separately and in order") {
		using intermediate = traits::intermediate_type;
		const volatile double opaque[] = {0x1.0000002p0, 0x1.0000004p0, 0x1p53, 1.};
		const intermediate a = double(opaque[0]);
		const intermediate rounded_square = double(opaque[1]);
		CHECK((a * a - rounded_square).to_bits() == 0);
		CHECK((rounded_square - a * a).to_bits() == 0);

		const intermediate big = double(opaque[2]);
		const intermediate small = double(opaque[3]);
		CHECK((big + small - big).to_bits() == 0);
	}
	SUBCASE("A division is not a multiplication by the reciprocal") {
		const fp five = to_fp(5.f);
		CHECK(bits_of(five / fp(3.f)) == 0x3fd5'5555_bits);
		CHECK(bits_of(five * (one / fp(3.f))) == 0x3fd5'5556_bits);
	}
	SUBCASE("Identities with special values are not simplified") {
		const fp infinite = to_fp(infinity);
		CHECK(det_float::isnan(infinite - infinite));
		CHECK(det_float::isnan(to_fp(quiet_nan) * fp(0.f)));
		CHECK(bits_of(to_fp(-0.f) + fp(0.f)) == float_bits(0.f));
	}
}

namespace {
constexpr fp constant_zero = 0.f;
constexpr fp constant_negative_zero = -0.f;

fp floor_of_ceil(fp x, bool) {
	return det_float::floor(det_float::ceil(x));
}

fp floor_or_ceil(fp x, bool is_ceil) {
	return is_ceil ? det_float::ceil(x) : det_float::floor(x);
}

fp zero_from_float(fp, bool is_negative) {
	fp zero = 0.f;
	if (is_negative)
		zero = -0.f;
	return zero;
}

fp zero_from_bits(fp, bool is_negative) {
	return is_negative ? fp::from_bits(0x8000'0000) : fp::from_bits(0);
}

fp zero_from_constants(fp, bool is_negative) {
	fp zero = constant_zero;
	if (is_negative)
		zero = constant_negative_zero;
	return zero;
}

// GCC can merge two functions that differ only in the sign of a zero

fp positive_zero_function(fp, bool) {
	return 0.f;
}

fp negative_zero_function(fp, bool) {
	return -0.f;
}

/// The compiler cannot inline the function here, so it has to return its zero as a float. Only this shows a merge
void check_negative_zero(fp (*function)(fp, bool)) {
	fp (*volatile opaque_function)(fp, bool) = function;
	CHECK(bits_of(opaque_function(to_fp(-0.5f), true)) == float_bits(-0.f));
}
} // namespace

TEST_CASE("The compiler does not merge 0 and -0") {
	check_negative_zero(floor_of_ceil);
	check_negative_zero(floor_or_ceil);
	check_negative_zero(zero_from_float);
	check_negative_zero(zero_from_bits);
}

TEST_CASE("The compiler does not merge functions that differ in the sign of a zero") {
	fp (*volatile positive_zero)(fp, bool) = positive_zero_function;
	CHECK(bits_of(positive_zero(fp(1.f), false)) == float_bits(0.f));
	check_negative_zero(negative_zero_function);
}

TEST_CASE("The compiler does not merge a constexpr 0 and -0" * doctest::should_fail(is_constant_zero_wrong)) {
	check_negative_zero(zero_from_constants);
}

TEST_CASE("addition") {
	check_binary<[](fp a, fp b) { return a + b; }, [](fp a, fp b) { return is_finite(a, b) && fits_float(double(a.to_float()) + double(b.to_float())); }>(0x3e4a'351a,
			{0x67ae'2d95, 0x726a'9ce8, 0x8e65'f961, 0x8146'b60f, 0x3c9f'4cdf, 0x222a'763b, 0x324b'b677, 0x249a'8cd7});
}

TEST_CASE("subtraction") {
	check_binary<[](fp a, fp b) { return a - b; }, [](fp a, fp b) { return is_finite(a, b) && fits_float(double(a.to_float()) - double(b.to_float())); }>(0xaaa2'2c10,
			{0x5fa5'a123, 0x6636'e80b, 0xeb20'c5ff, 0x9080'3b97, 0x93a1'23ca, 0xa9f6'7aee, 0xdbb8'148c, 0x0a0d'8f5d});
}

TEST_CASE("multiplication") {
	check_binary<[](fp a, fp b) { return a * b; }, [](fp a, fp b) { return is_finite(a, b) && fits_float(double(a.to_float()) * double(b.to_float())); }>(0x58d7'3817,
			{0xdb4e'1b9a, 0xb4b4'be29, 0xe7af'02c0, 0x3581'1694, 0x03d9'f21a, 0x798b'b34e, 0x849e'4a68, 0x7c60'ac99});
}

TEST_CASE("division") {
	check_binary<[](fp a, fp b) { return a / b; }, [](fp a, fp b) { return is_finite(a, b) && b != fp(0.f) && fits_float(double(a.to_float()) / double(b.to_float())); }>(0x26c2'2022,
			{0xc0c2'8b93, 0x8b81'ee7f, 0x5910'4cf8, 0x7aef'ac3d, 0x331a'44ab, 0x9692'a058, 0xfec2'b19a, 0x4cc4'4563});
}

TEST_CASE("comparisons") {
	check_binary<[](fp a, fp b) { return (a < b) | (a <= b) << 1 | (a == b) << 2 | (a != b) << 3 | (a >= b) << 4 | (a > b) << 5; }>(0x791d'5f9f,
			{0x0df3'b6d7, 0x2c12'67b4, 0x0d97'6ed5, 0x686e'2e52, 0xec74'555d, 0xdcac'b31b, 0xef08'cfe5, 0x4a3b'ae1f});
}

TEST_CASE("negation") {
	check_unary<[](fp x) { return -x; }, is_any>(0x4316'f726,
			{0x9361'7e0b, 0xe68c'5393, 0x461a'6109, 0xf99b'04fe, 0x6032'64ab, 0x7d64'fc1a, 0xd4af'be83, 0x1e6a'617e});
}

TEST_CASE("conversion to int32_t") {
	check_unary<[](fp x) { return static_cast<int32_t>(x); }, is_any>(0x62f9'98ed,
			{0xce81'aa35, 0x7a23'8fb9, 0x8b40'05d1, 0x6434'75d5, 0x2721'ab39, 0xc323'8526, 0x1899'3048, 0x8421'dc0a});
}

TEST_CASE("conversion to uint32_t") {
	check_unary<[](fp x) { return static_cast<uint32_t>(x); }, is_any>(0x57d7'a7f1,
			{0xce81'aa35, 0x7a23'8fb9, 0xcef5'7783, 0xf00c'95a7, 0x2721'ab39, 0xa9e4'7baf, 0x6ba6'2b3b, 0x09fb'b182});
}

TEST_CASE("conversion to int64_t") {
	check_unary<[](fp x) { return static_cast<int64_t>(x); }, is_any>(0x64a2'f355,
			{0xce81'aa35, 0x7a23'8fb9, 0x9e6b'fe77, 0x84ad'0aa8, 0x2721'ab39, 0xc323'8526, 0xff6d'416c, 0x40ea'3922});
}

TEST_CASE("abs") {
	check_unary<det_float::abs<fp>, is_any>(0x33f4'a507,
			{0x10c2'db5b, 0xe107'4e3f, 0x3cce'fab1, 0x6620'6c8e, 0x6032'64ab, 0x7d64'fc1a, 0xd4af'be83, 0x1e6a'617e});
}

TEST_CASE("copysign") {
	check_binary<det_float::copysign<fp>, is_any>(0x6978'37ce,
			{0x5fb2'166b, 0xb11f'1ac5, 0xf600'7bdc, 0x4acd'066b, 0x08a8'2922, 0x2743'9a7b, 0xb1c4'c05a, 0xaf51'4d97});
}

TEST_CASE("sign") {
	check_unary<det_float::sign<fp>>(0xefdb'c0b0,
			{0x0b54'1ef5, 0x5713'8863, 0x0ccb'7310, 0x21e6'6c61, 0x04e9'1cb7, 0xbe18'84a3, 0x9f5e'0eeb, 0xe609'71a7});
}

TEST_CASE("isfinite") {
	check_unary<det_float::isfinite<fp>, is_any>(0x8cef'59e7,
			{0x1b5f'24da, 0x5713'8863, 0x0ccb'7310, 0xbc29'5dbb, 0xa7d1'794f, 0x2e5f'4b2c, 0x0047'edd3, 0xcbfe'08e9});
}

TEST_CASE("decompose") {
	constexpr auto parts = [](fp x) -> uint64_t {
		if (!det_float::isfinite(x)) // Not allowed
			return 0;
		const auto [mantissa, exponent] = det_float::decompose(x);
		return uint64_t(mantissa) << 32 | uint32_t(exponent);
	};
	check_unary<parts, is_any>(0xbe62'e2c0,
			{0xf12a'10c4, 0x8bf1'8068, 0x524e'ec64, 0x5a8b'8d78, 0x874f'0130, 0x4912'e3a4, 0x89c3'f5c3, 0xadc8'2f39});
}

TEST_CASE("sqrt") {
	constexpr uint32_t sample_checksum = 0x7e3d'57cd;
	constexpr checksums block_checksums = {0x798f'ea3a, 0x6f57'ae57, 0xd9f9'371e, 0x3b7d'2d59, 0x16fa'a4dd, 0xaa24'07d0, 0x1810'f170, 0xd5d2'cbf4};
	check_unary<det_float::sqrt<fp>, is_not_negative>(sample_checksum, block_checksums);
	// At run time, sqrt uses the CPU instruction instead
	check_unary<det_float::detail::sqrt_in_integers<fp>, is_not_negative>(sample_checksum, block_checksums);
}

TEST_CASE("floor") {
	check_unary<det_float::floor<fp>, is_any>(0x0442'1069,
			{0xce81'aa35, 0xcb14'3c1b, 0x0972'11f5, 0x6620'6c8e, 0x95d9'8452, 0x2fcd'0aaa, 0xbb11'35dd, 0xdc64'73be});
}

TEST_CASE("ceil") {
	check_unary<det_float::ceil<fp>, is_any>(0xae39'1a23,
			{0x7f31'6212, 0x7488'c27b, 0xd9cd'6c45, 0x6620'6c8e, 0x06b1'd6e5, 0xc185'3477, 0x9c26'ab3b, 0xdc64'73be});
}

TEST_CASE("trunc") {
	check_unary<det_float::trunc<fp>, is_any>(0x22ed'99c7,
			{0xce81'aa35, 0xcb14'3c1b, 0x0972'11f5, 0x6620'6c8e, 0x06b1'd6e5, 0xc185'3477, 0x9c26'ab3b, 0xdc64'73be});
}

TEST_CASE("round") {
	check_unary<det_float::round<fp>, is_any>(0xb5ea'9227,
			{0xce81'aa35, 0xeb36'0201, 0x0492'5344, 0x6620'6c8e, 0x06b1'd6e5, 0x5c69'842a, 0x1fc1'656d, 0xdc64'73be});
}

TEST_CASE("exp") {
	check_unary<det_float::exp<fp>>(0xa998'3c77,
			{0x9260'0856, 0x0598'747e, 0x12b8'cc96, 0xd618'105b, 0xd872'8bf1, 0x65a1'24f2, 0x4c60'8521, 0x880f'fdc0});
}

TEST_CASE("log") {
	check_unary<det_float::log<fp>, is_not_negative>(0x15d7'4390,
			{0x61d1'9afc, 0x2c27'1c17, 0x0ca2'd91b, 0x56f7'2208, 0x2ac9'0b46, 0xaa24'07d0, 0x1810'f170, 0xd5d2'cbf4});
}

TEST_CASE("log10") {
	check_unary<det_float::log10<fp>, is_positive>(0x1b2c'da42,
			{0xbff4'8508, 0xb82c'd3f8, 0x6d37'5350, 0x2472'b932, 0x2ac9'0b46, 0xaa24'07d0, 0x1810'f170, 0xd5d2'cbf4});
}

TEST_CASE("asin") {
	check_unary<det_float::asin<fp>, is_fraction>(0x6f2b'0375,
			{0x10c2'db5b, 0xa56f'5833, 0xb5d0'ac4c, 0xea25'fa08, 0xb1fd'542c, 0x28b5'f6ba, 0x1810'f170, 0xd5d2'cbf4});
}

TEST_CASE("acos") {
	check_unary<det_float::acos<fp>, is_fraction>(0x7951'59ec,
			{0x7e03'ca25, 0xdc4a'baab, 0xb5d0'ac4c, 0xea25'fa08, 0x615d'0501, 0x52c6'f9db, 0x1810'f170, 0xd5d2'cbf4});
}

TEST_CASE("atan") {
	check_unary<det_float::atan<fp>, is_any>(0x5dcd'545f,
			{0x10c2'db5b, 0xd5d4'3987, 0x4aa1'c7aa, 0x847a'3505, 0xb1fd'542c, 0xe802'89d6, 0x8c3d'5db9, 0x2005'830e});
}

TEST_CASE("sin") {
	check_unary<det_float::sin<fp>, is_finite>(0xf64d'3a86,
			{0x10c2'db5b, 0xf5c9'3995, 0xaecf'0332, 0x822b'04d5, 0xb1fd'542c, 0x6661'b105, 0x31ad'a741, 0xf617'acbd});
}

TEST_CASE("cos") {
	check_unary<det_float::cos<fp>, is_finite>(0xf94d'3d2c,
			{0x9260'0856, 0xe355'463c, 0xf96b'c82f, 0x98ae'f03a, 0xd872'8bf1, 0x2a23'778e, 0x9380'eba1, 0x90fa'a795});
}

TEST_CASE("tan") {
	check_unary<det_float::tan<fp>, is_finite>(0x4801'6426,
			{0x10c2'db5b, 0xf1a5'7be9, 0x6195'f03b, 0x2b76'afb4, 0xb1fd'542c, 0x26ec'5cdd, 0x6e7c'ed13, 0x5012'6547});
}

TEST_CASE("min") {
	check_binary<det_float::min<fp>, is_any>(0x34d2'2b30,
			{0x7432'4beb, 0x2cc5'6537, 0xe276'ee0a, 0x2c46'5c98, 0x5ff3'1484, 0xc177'2c3d, 0xee6f'8c5c, 0xcf45'b947});
}

TEST_CASE("max") {
	check_binary<det_float::max<fp>, is_any>(0x9615'a48e,
			{0x326b'6e92, 0x5fcc'9159, 0xbf60'3b18, 0xc9c6'1973, 0x10a1'b272, 0x1a6e'f43f, 0xb68a'842c, 0x13b1'715b});
}

TEST_CASE("fmod") {
	check_binary<det_float::fmod<fp>, [](fp a, fp b) { return is_finite(a, a) && is_number(b, b) && b != fp(0.f); }>(0x6453'72f8,
			{0x146e'4de5, 0x5709'1398, 0x4247'a202, 0x25c1'b080, 0x83df'fd03, 0xaf33'682d, 0x1208'58e9, 0x9b1d'9945});
}

TEST_CASE("to_ratio") {
	constexpr auto terms = [](fp x) -> uint64_t {
		if (!(det_float::abs(x) < fp(0x1p63f))) // Not allowed, except -0x1p63
			return 0;
		const auto [numerator, denominator] = det_float::to_ratio(x);
		return mix(uint64_t(numerator)) ^ denominator;
	};
	check_unary<terms, is_number>(0xb0bc'437a,
			{0xf2fe'cf2a, 0x9c06'e76e, 0x84ca'a3e2, 0xf1f8'6010, 0x2963'22f7, 0x1171'2dba, 0x3f8c'da49, 0x09fb'b182});
}

TEST_CASE("from_ratio") {
	check_binary<[](fp a, fp b) { return det_float::from_ratio<fp>(int64_t(random_integer(a)), random_integer(b) | 1); }, is_any>(0x984a'1849,
			{0x5766'ad33, 0x5715'89f3, 0x51fb'5036, 0x91fa'2c8c, 0x0645'54d7, 0xc193'bcd8, 0x2024'6d77, 0xc75d'eddd});
}

TEST_CASE("atan2") {
	check_binary<det_float::atan2<fp>>(0x6015'1946,
			{0x7485'807f, 0x827f'0021, 0x2c24'6bb2, 0x2392'6fbe, 0x4c5f'163e, 0x6e62'6e93, 0x05b6'6c3b, 0xa732'7134});
}
