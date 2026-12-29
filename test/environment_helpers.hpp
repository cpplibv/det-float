// Project: det-float, File: test/environment_helpers.hpp

#pragma once

#include <cfenv>
#include <cstdint>
#include <vector>

#if defined(__x86_64__) || defined(_M_X64)
#	include <pmmintrin.h>
#endif

namespace det_float::test {
struct default_environment_guard {
	default_environment_guard() = default;
	default_environment_guard(const default_environment_guard&) = delete;
	default_environment_guard& operator=(const default_environment_guard&) = delete;
	~default_environment_guard() {
		std::fesetenv(FE_DFL_ENV);
	}
};

struct environment_change {
	const char* name;
	void (*apply)();
};

/// The modes of the CPU that flush subnormals to zero. RISC-V64 has none
inline std::vector<environment_change> flush_modes() {
#if defined(__x86_64__) || defined(_M_X64)
	return {
			{"flush results", [] { _mm_setcsr(_mm_getcsr() | _MM_FLUSH_ZERO_ON); }},
			{"flush inputs", [] { _mm_setcsr(_mm_getcsr() | _MM_DENORMALS_ZERO_ON); }},
			{"flush inputs and results", [] { _mm_setcsr(_mm_getcsr() | _MM_FLUSH_ZERO_ON | _MM_DENORMALS_ZERO_ON); }},
	};
#elif defined(__aarch64__)
	return {{"flush inputs and results", [] {
				 constexpr uint64_t flush_to_zero = 1u << 24;
				 uint64_t fpcr;
				 asm volatile("mrs %0, fpcr" : "=r"(fpcr));
				 asm volatile("msr fpcr, %0" : : "r"(fpcr | flush_to_zero));
			 }}};
#else
	return {};
#endif
}
} // namespace det_float::test
