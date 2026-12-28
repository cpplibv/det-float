// Project: det-float, File: test/test_numbers.cpp

#include "test_helpers.hpp"

#include <det_float/numbers.hpp>

#include <numbers>

using namespace det_float::test;

TEST_CASE("The constants are the nearest floats") {
	struct constant_case {
		const char* name;
		fp actual;
		float_bits expected;
	};
	constexpr constant_case cases[] = {
			{"e", det_float::e_v<fp>, std::numbers::e_v<float>},
			{"log2e", det_float::log2e_v<fp>, std::numbers::log2e_v<float>},
			{"log10e", det_float::log10e_v<fp>, std::numbers::log10e_v<float>},
			{"pi", det_float::pi_v<fp>, std::numbers::pi_v<float>},
			{"inv_pi", det_float::inv_pi_v<fp>, std::numbers::inv_pi_v<float>},
			{"inv_sqrtpi", det_float::inv_sqrtpi_v<fp>, std::numbers::inv_sqrtpi_v<float>},
			{"ln2", det_float::ln2_v<fp>, std::numbers::ln2_v<float>},
			{"ln10", det_float::ln10_v<fp>, std::numbers::ln10_v<float>},
			{"sqrt2", det_float::sqrt2_v<fp>, std::numbers::sqrt2_v<float>},
			{"sqrt3", det_float::sqrt3_v<fp>, std::numbers::sqrt3_v<float>},
			{"inv_sqrt3", det_float::inv_sqrt3_v<fp>, std::numbers::inv_sqrt3_v<float>},
			{"egamma", det_float::egamma_v<fp>, std::numbers::egamma_v<float>},
			{"phi", det_float::phi_v<fp>, std::numbers::phi_v<float>},
	};
	for (const auto& [name, actual, expected] : cases) {
		CAPTURE(name);
		CHECK(bits_of(actual) == expected);
	}
}
