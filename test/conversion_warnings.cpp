// Project: det-float, File: test/conversion_warnings.cpp

// CMakeLists.txt compiles this file with -Wconversion, once for each case. Case 0 must not give a warning, and every
// other case must give one

#include <det_float/ieee_float_inline_asm.hpp>

using real = det_float::ieee_float_inline_asm;

void use(real);

void convert(real x, int integer, long long wide_integer, double number, short small_integer) {
#if WARNING_CASE == 0
	use(1);
	use(0.5);
	use(true);
	use(small_integer);
	use(2 * x + 0.5);
	x += 1;
	use(real(integer));
	use(static_cast<real>(number));
	use(real(16'777'217));
#elif WARNING_CASE == 1
	use(integer);
#elif WARNING_CASE == 2
	use(wide_integer);
#elif WARNING_CASE == 3
	use(number);
#elif WARNING_CASE == 4
	use(16'777'217);
#elif WARNING_CASE == 5
	use(x * integer);
#elif WARNING_CASE == 6
	use(number * x);
#elif WARNING_CASE == 7
	x += number;
#endif
}
