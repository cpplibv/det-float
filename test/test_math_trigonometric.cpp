#include "test_helpers.hpp"

#include <det_float/math/acos.hpp>
#include <det_float/math/asin.hpp>
#include <det_float/math/atan.hpp>
#include <det_float/math/atan2.hpp>
#include <det_float/math/cos.hpp>
#include <det_float/math/sin.hpp>
#include <det_float/math/tan.hpp>

using namespace det_float::test;

namespace {
constexpr float pi = 3.1415927f;
constexpr float half_pi = 1.5707964f;
constexpr float quarter_pi = 0.78539816f;
} // namespace

TEST_CASE("sin and cos have a small absolute error up to 9/4 pi") {
	constexpr double max_error = 3e-7;
	check_absolute(det_float::sin<fp>, max_error,
			{
					{0.5f, 0.47942554f},
					{1.f, 0.84147098f},
					{2.f, 0.90929743f},
					{3.f, 0.14112001f},
					{pi, -8.742278e-08f},
					{4.f, -0.7568025f},
					{5.f, -0.95892427f},
					{6.f, -0.2794155f},
					{7.f, 0.6569866f},
			});
	check_absolute(det_float::cos<fp>, max_error,
			{
					{0.5f, 0.87758256f},
					{1.f, 0.54030231f},
					{half_pi, -4.371139e-08f},
					{2.f, -0.41614684f},
					{3.f, -0.9899925f},
					{4.f, -0.65364362f},
					{5.f, 0.28366219f},
					{6.f, 0.96017029f},
					{7.f, 0.75390225f},
			});
}

TEST_CASE("sin, cos and tan reduce arguments above 9/4 pi") {
	// One argument per quadrant. The error of the reduction grows with the argument
	constexpr double max_error = 1e-6;
	check_absolute(det_float::sin<fp>, max_error, {{8.f, 0.98935825f}, {10.f, -0.54402111f}, {11.f, -0.99999021f}, {12.f, -0.53657292f}});
	check_absolute(det_float::cos<fp>, max_error, {{8.f, -0.14550003f}, {10.f, -0.83907153f}, {11.f, 0.004425698f}, {12.f, 0.84385396f}});
	check_absolute(det_float::tan<fp>, max_error, {{8.75f, -0.80006071f}, {10.f, 0.64836083f}, {10.5f, 1.8499f}, {12.f, -0.63585993f}});
}

TEST_CASE("tan is accurate to 2 ulp up to pi/4, and to 16 ulp away from its zeros and poles up to 9/4 pi") {
	check_ulp(det_float::tan<fp>, 2,
			{
					{0.001f, 0.0010000004f},
					{0.5f, 0.54630249f},
					{0.75f, 0.93159646f},
			});
	check_ulp(det_float::tan<fp>, 16,
			{
					{1.f, 1.5574077f},
					{1.5f, 14.10142f},
					{2.f, -2.1850399f},
					{4.f, 1.1578213f},
					{5.f, -3.380515f},
					{7.f, 0.87144798f},
			});
}

TEST_CASE("asin is accurate to 3 ulp") {
	check_ulp(det_float::asin<fp>, 3,
			{
					{0.001f, 0.0010000002f},
					{0.25f, 0.25268026f},
					{0.5f, 0.52359878f},
					{0.75f, 0.84806208f},
					{0.99f, 1.4292569f},
					{1.f, half_pi},
			});
}

TEST_CASE("acos is accurate to 1 ulp") {
	check_ulp(det_float::acos<fp>, 1,
			{
					{-1.f, pi},
					{-0.99f, 3.0000533f},
					{-0.75f, 2.4188584f},
					{-0.25f, 1.8234766f},
					{0.f, half_pi},
					{-0.f, half_pi},
					{0.25f, 1.3181161f},
					{0.5f, 1.0471976f},
					{0.75f, 0.72273425f},
					{0.99f, 0.14153941f},
			});
	check_exact(det_float::acos<fp>, {{1.f, 0.f}});
}

TEST_CASE("atan is accurate to 1 ulp") {
	check_ulp(det_float::atan<fp>, 1,
			{
					{0.001f, 0.00099999971f},
					{0.25f, 0.24497866f},
					{0.5f, 0.46364761f},
					{1.f, quarter_pi},
					{1.5f, 0.98279372f},
					{10.f, 1.4711277f},
					{1000.f, 1.5697963f},
					{1e30f, half_pi},
					{infinity, half_pi},
			});
}

TEST_CASE("The trigonometric functions keep zeros and tiny arguments") {
	for (const float_bits input : {float_bits(0.f), min_subnormal, max_subnormal, min_normal, float_bits(1e-10f)}) {
		check_exact(det_float::sin<fp>, {{input, input}, {-input, -input}});
		check_exact(det_float::tan<fp>, {{input, input}, {-input, -input}});
		check_exact(det_float::asin<fp>, {{input, input}, {-input, -input}});
		check_exact(det_float::atan<fp>, {{input, input}, {-input, -input}});
		check_exact(det_float::cos<fp>, {{input, 1.f}, {-input, 1.f}});
	}
}

TEST_CASE("The trigonometric functions are exactly odd or even") {
	const std::initializer_list<float_bits> arguments = {0.1f, 1.f, 2.f, 3.f, 4.f, 5.f, 6.f, 7.f, 8.f, 9.f, 10.f};
	check_odd(det_float::sin<fp>, arguments);
	check_even(det_float::cos<fp>, arguments);
	check_odd(det_float::tan<fp>, arguments);
	check_odd(det_float::atan<fp>, arguments);
	check_odd(det_float::asin<fp>, {0.1f, 0.4f, 0.6f, 0.9f, 1.f});
}

TEST_CASE("The trigonometric functions give NaN outside their domain and for NaN") {
	check_nan(det_float::sin<fp>, {infinity, -infinity, quiet_nan});
	check_nan(det_float::cos<fp>, {infinity, -infinity, quiet_nan});
	check_nan(det_float::tan<fp>, {infinity, -infinity, quiet_nan});
	check_nan(det_float::asin<fp>, {0x1.000002p0f, -0x1.000002p0f, infinity, quiet_nan});
	check_nan(det_float::acos<fp>, {0x1.000002p0f, -0x1.000002p0f, -infinity, quiet_nan});
	check_nan(det_float::atan<fp>, {quiet_nan});
}

TEST_CASE("atan2 is accurate to 2 ulp in every quadrant") {
	check_ulp(det_float::atan2<fp>, 2,
			{
					{1.f, 1.f, quarter_pi},
					{1.f, 2.f, 0.46364761f},
					{2.f, 1.f, 1.1071487f},
					{1.f, -2.f, 2.677945f},
					{-1.f, -2.f, -2.677945f},
					{-1.f, 2.f, -0.46364761f},
					{1e-3f, -1.f, 3.1405927f},
					{1e20f, 1e19f, 1.4711277f},
					{min_subnormal, min_subnormal, quarter_pi},
					{1e30f, -1.f, half_pi},
					{-1.f, 1e-30f, -half_pi},
					{1.f, -1e30f, pi},
			});
}

TEST_CASE("atan2 handles zeros and infinities like IEEE 754") {
	check_exact(det_float::atan2<fp>,
			{
					{0.f, 0.f, 0.f},
					{-0.f, 0.f, -0.f},
					{0.f, 1.f, 0.f},
					{-0.f, 1.f, -0.f},
					{-0.f, 2.f, -0.f},
					{1.f, infinity, 0.f},
			});
	check_ulp(det_float::atan2<fp>, 1,
			{
					{0.f, -0.f, pi},
					{-0.f, -0.f, -pi},
					{0.f, -1.f, pi},
					{-0.f, -1.f, -pi},
					{1.f, 0.f, half_pi},
					{-1.f, -0.f, -half_pi},
					{1.f, -infinity, pi},
					{-1.f, -infinity, -pi},
					{infinity, 1.f, half_pi},
					{-infinity, -1.f, -half_pi},
					{infinity, infinity, quarter_pi},
					{-infinity, infinity, -quarter_pi},
					{infinity, -infinity, 2.3561945f},
					{-infinity, -infinity, -2.3561945f},
			});
	check_nan(det_float::atan2<fp>, {{quiet_nan, 1.f}, {1.f, quiet_nan}, {quiet_nan, infinity}, {0.f, quiet_nan}});
}

// atan2 returns the literal -0.0f here, and GCC drops its sign with fast math
TEST_CASE("atan2 of a negative number and infinity is -0" * doctest::skip(is_fast_math)) {
	check_exact(det_float::atan2<fp>, {{-1.f, infinity, -0.f}});
}
