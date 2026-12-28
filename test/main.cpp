// Project: det-float, File: test/main.cpp

#define DOCTEST_CONFIG_IMPLEMENT
#include <doctest/doctest.h>

#include <cfenv>

int main(int argc, char** argv) {
	// GCC and Clang link start code into -ffast-math programs that makes the CPU flush subnormals to zero.
	// No float class can undo that, so the tests start from the default environment
	std::fesetenv(FE_DFL_ENV);

	return doctest::Context(argc, argv).run();
}
