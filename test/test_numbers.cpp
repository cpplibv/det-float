#include "test_helpers.h"

#include "sixit/dmath/numbers.h"

#include <numbers>

using namespace sixit::dmath::test;

TEST_CASE("The constants are the nearest floats") {
	namespace numbers = sixit::dmath::numbers;

	struct constant_case {
		const char* name;
		fp actual;
		float_bits expected;
	};
	constexpr constant_case cases[] = {
			{"e", numbers::e_v<fp>, std::numbers::e_v<float>},
			{"log2e", numbers::log2e_v<fp>, std::numbers::log2e_v<float>},
			{"log10e", numbers::log10e_v<fp>, std::numbers::log10e_v<float>},
			{"pi", numbers::pi_v<fp>, std::numbers::pi_v<float>},
			{"inv_pi", numbers::inv_pi_v<fp>, std::numbers::inv_pi_v<float>},
			{"inv_sqrtpi", numbers::inv_sqrtpi_v<fp>, std::numbers::inv_sqrtpi_v<float>},
			{"ln2", numbers::ln2_v<fp>, std::numbers::ln2_v<float>},
			{"ln10", numbers::ln10_v<fp>, std::numbers::ln10_v<float>},
			{"sqrt2", numbers::sqrt2_v<fp>, std::numbers::sqrt2_v<float>},
			{"sqrt3", numbers::sqrt3_v<fp>, std::numbers::sqrt3_v<float>},
			{"inv_sqrt3", numbers::inv_sqrt3_v<fp>, std::numbers::inv_sqrt3_v<float>},
			{"egamma", numbers::egamma_v<fp>, std::numbers::egamma_v<float>},
			{"phi", numbers::phi_v<fp>, std::numbers::phi_v<float>},
	};
	for (const auto& [name, actual, expected] : cases) {
		CAPTURE(name);
		CHECK(bits_of(actual) == expected);
	}
}
