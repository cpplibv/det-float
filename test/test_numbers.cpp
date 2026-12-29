// Project: det-float, File: test/test_numbers.cpp

#include "test_helpers.hpp"

#include <numbers>

using namespace det_float::test;

TEST_CASE("The constants of std::numbers are the nearest floats") {
	struct constant_case {
		const char* name;
		fp actual;
		float_bits expected;
	};
	constexpr constant_case cases[] = {
			{"e", std::numbers::e_v<fp>, std::numbers::e_v<float>},
			{"log2e", std::numbers::log2e_v<fp>, std::numbers::log2e_v<float>},
			{"log10e", std::numbers::log10e_v<fp>, std::numbers::log10e_v<float>},
			{"pi", std::numbers::pi_v<fp>, std::numbers::pi_v<float>},
			{"inv_pi", std::numbers::inv_pi_v<fp>, std::numbers::inv_pi_v<float>},
			{"inv_sqrtpi", std::numbers::inv_sqrtpi_v<fp>, std::numbers::inv_sqrtpi_v<float>},
			{"ln2", std::numbers::ln2_v<fp>, std::numbers::ln2_v<float>},
			{"ln10", std::numbers::ln10_v<fp>, std::numbers::ln10_v<float>},
			{"sqrt2", std::numbers::sqrt2_v<fp>, std::numbers::sqrt2_v<float>},
			{"sqrt3", std::numbers::sqrt3_v<fp>, std::numbers::sqrt3_v<float>},
			{"inv_sqrt3", std::numbers::inv_sqrt3_v<fp>, std::numbers::inv_sqrt3_v<float>},
			{"egamma", std::numbers::egamma_v<fp>, std::numbers::egamma_v<float>},
			{"phi", std::numbers::phi_v<fp>, std::numbers::phi_v<float>},
	};
	for (const auto& [name, actual, expected] : cases) {
		CAPTURE(name);
		CHECK(bits_of(actual) == expected);
	}
}
