#ifndef sixit_dmath_test_scan_h_included
#define sixit_dmath_test_scan_h_included

#include "test_helpers.h"

#include <algorithm>
#include <atomic>
#include <concepts>
#include <cstdint>
#include <future>
#include <thread>
#include <vector>

namespace sixit::dmath::test {
constexpr uint64_t float_count = uint64_t(1) << 32;

/// The most indices that scan gives to one call
constexpr std::size_t scan_chunk_size = 4096;

/// Calls visit(first, last, result) for chunks that cover every index below count, on all CPU threads.
/// Each thread has its own Result, and the merge of these is the return value: the order of the chunks must not matter
template <std::default_initializable Result, std::invocable<uint64_t, uint64_t, Result&> Visit>
Result scan(uint64_t count, Visit visit) {
	std::atomic<uint64_t> next_chunk = 0;
	const auto visit_chunks = [&] {
		Result result;
		for (uint64_t first; (first = next_chunk.fetch_add(scan_chunk_size)) < count;)
			visit(first, std::min(first + scan_chunk_size, count), result);
		return result;
	};

	std::vector<std::future<Result>> parts;
	for (unsigned thread = 0; thread < std::max(std::thread::hardware_concurrency(), 1u); ++thread)
		parts.push_back(std::async(std::launch::async, visit_chunks));

	Result total;
	for (auto& part : parts)
		total.merge(part.get());
	return total;
}

/// The finalizer of SplitMix64: a bijection that spreads every input bit over the whole result
constexpr uint64_t mix(uint64_t value) {
	value = (value ^ value >> 30) * 0xbf58'476d'1ce4'e5b9;
	value = (value ^ value >> 27) * 0x94d0'49bb'1331'11eb;
	return value ^ value >> 31;
}

/// The input with this index of a sample: every sign and exponent with a few fractions, then pseudo random bits
constexpr float_bits sample_input(uint64_t index) {
	// 1 and its neighbors, 1.25, 1.5, pi / 2 and 1.75, each times every power of two
	constexpr uint32_t fractions[] = {0x00'0000, 0x00'0001, 0x20'0000, 0x40'0000, 0x49'0fdb, 0x60'0000, 0x7f'fffe, 0x7f'ffff};
	constexpr uint64_t sign_and_exponent_count = 1 << 9;

	if (index < std::size(fractions) * sign_and_exponent_count)
		return float_bits(uint32_t(index / std::size(fractions)) << 23 | fractions[index % std::size(fractions)]);
	return float_bits(uint32_t(mix(index)));
}

/// The input pair with this index of a sample: every pair of the special values, then pseudo random bits
constexpr input_pair sample_pair(uint64_t index) {
	constexpr float_bits specials[] = {
			0.f, min_subnormal, max_subnormal, min_normal, 0x1.fffffep-2f, 0.5f, 0x1.fffffep-1f, 1.f,
			0x1.000002p0f, 3.f, 0x1.921fb6p1f, 0x1p23f, max_finite, infinity, 0x7f80'0001_bits, quiet_nan};
	constexpr uint64_t signed_special_count = 2 * std::size(specials);
	const auto signed_special = [&](uint64_t i) { return i % 2 == 0 ? specials[i / 2] : -specials[i / 2]; };

	if (index < signed_special_count * signed_special_count)
		return {signed_special(index / signed_special_count), signed_special(index % signed_special_count)};

	const uint64_t random = mix(index);
	const uint32_t a = uint32_t(random >> 32);
	uint32_t b = uint32_t(random);
	// Half of the pairs get close exponents. Most results of distant exponents are trivial
	if (index % 2 == 0) {
		constexpr uint32_t high_exponent_bits = 0x7c00'0000;
		b = (b & ~high_exponent_bits) | (a & high_exponent_bits);
	}
	return {float_bits(a), float_bits(b)};
}
} // namespace sixit::dmath::test

#endif // sixit_dmath_test_scan_h_included
