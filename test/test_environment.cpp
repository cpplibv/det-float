// Project: det-float, File: test/test_environment.cpp

#include "environment_helpers.hpp"

#include <det_float/environment.hpp>

#include <doctest/doctest.h>

#include <cfenv>
#include <thread>

using namespace det_float::test;
using det_float::is_default_float_environment;

namespace {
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

TEST_CASE("The environment check rejects each flush mode") {
	for (const auto& [name, enable] : flush_modes()) {
		CAPTURE(name);
		CHECK_FALSE(is_default_after(enable));
		CHECK(is_default_float_environment());
	}
}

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
