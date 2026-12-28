// Project: det-float, File: test/test_environment.cpp

#include <det_float/environment.hpp>

#include <doctest/doctest.h>

#include <cfenv>
#include <cstdint>
#include <thread>

#if defined(__x86_64__) || defined(_M_X64)
#	include <pmmintrin.h>
#endif

using det_float::is_default_float_environment;

namespace {
struct default_environment_guard {
	default_environment_guard() = default;
	default_environment_guard(const default_environment_guard&) = delete;
	default_environment_guard& operator=(const default_environment_guard&) = delete;
	~default_environment_guard() {
		std::fesetenv(FE_DFL_ENV);
	}
};

/// The result of the check after the change. No CHECK runs in the changed environment
template <typename Change>
bool is_default_after(Change change) {
	const default_environment_guard guard;
	change();
	return is_default_float_environment();
}
} // namespace

TEST_CASE("The environment check accepts the default environment") {
	CHECK(is_default_float_environment());
}

TEST_CASE("The environment check rejects the other rounding modes") {
	for (const int mode : {FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO}) {
		CAPTURE(mode);
		CHECK_FALSE(is_default_after([mode] { std::fesetround(mode); }));
		CHECK(is_default_float_environment());
	}
	CHECK(is_default_after([] { std::fesetround(FE_TONEAREST); }));
}

// No CHECK between the calls on purpose: it can hide that the compiler reuses the first result
TEST_CASE("The environment check sees a change between two calls") {
	const bool is_default_before = is_default_float_environment();
	const bool is_default_changed = is_default_after([] { std::fesetround(FE_UPWARD); });
	const bool is_default_restored = is_default_float_environment();
	CHECK(is_default_before);
	CHECK_FALSE(is_default_changed);
	CHECK(is_default_restored);
}

#if defined(__x86_64__) || defined(_M_X64)
TEST_CASE("The environment check rejects each flush mode") {
	for (const unsigned flush_modes : {_MM_FLUSH_ZERO_ON, _MM_DENORMALS_ZERO_ON, _MM_FLUSH_ZERO_ON | _MM_DENORMALS_ZERO_ON}) {
		CAPTURE(flush_modes);
		CHECK_FALSE(is_default_after([flush_modes] { _mm_setcsr(_mm_getcsr() | flush_modes); }));
		CHECK(is_default_float_environment());
	}
}
#elif defined(__aarch64__)
TEST_CASE("The environment check rejects the flush mode") {
	CHECK_FALSE(is_default_after([] {
		constexpr uint64_t flush_to_zero = 1u << 24;
		uint64_t fpcr;
		asm volatile("mrs %0, fpcr" : "=r"(fpcr));
		asm volatile("msr fpcr, %0" : : "r"(fpcr | flush_to_zero));
	}));
	CHECK(is_default_float_environment());
}
#endif

TEST_CASE("The environment check reports the environment of the calling thread") {
	bool is_default_in_thread = true;
	std::thread([&] { is_default_in_thread = is_default_after([] { std::fesetround(FE_UPWARD); }); }).join();
	CHECK_FALSE(is_default_in_thread);
	CHECK(is_default_float_environment());

	// The new thread can inherit the environment, so it sets its own
	const bool is_default_here = is_default_after([&] {
		std::fesetround(FE_UPWARD);
		std::thread([&] {
			std::fesetenv(FE_DFL_ENV);
			is_default_in_thread = is_default_float_environment();
		}).join();
	});
	CHECK(is_default_in_thread);
	CHECK_FALSE(is_default_here);
}
