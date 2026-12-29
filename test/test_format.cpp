// Project: det-float, File: test/test_format.cpp

#include "environment_helpers.hpp"
#include "test_helpers.hpp"

#include <det_float/environment.hpp>
#include <det_float/format.hpp>

#include <algorithm>
#include <cfenv>
#include <charconv>
#include <climits>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <format>
#include <initializer_list>
#include <limits>
#include <locale>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

using namespace det_float::test;

namespace {
template <typename CharT>
using context_for = std::conditional_t<std::is_same_v<CharT, char>, std::format_context, std::wformat_context>;

/// Only for ASCII
template <typename CharT>
std::basic_string<CharT> to_string_of(std::string_view text) {
	return {text.begin(), text.end()};
}

std::string to_ascii(const std::string& text) {
	return text;
}

std::string to_ascii(const std::wstring& text) {
	std::string result;
	for (const wchar_t character : text)
		result += character < 0x80 ? char(character) : '?';
	return result;
}

/// Checks the format string at run time, so it can come from a table
template <typename CharT, typename... Args>
std::string format_at_runtime(std::string_view format_string, const Args&... args) {
	return to_ascii(std::vformat(to_string_of<CharT>(format_string), std::make_format_args<context_for<CharT>>(args...)));
}

std::vector<environment_change> environments() {
	std::vector<environment_change> result = flush_modes();
	result.push_back({"default", [] {}});
	result.push_back({"round upward", [] { std::fesetround(FE_UPWARD); }});
	result.push_back({"round downward", [] { std::fesetround(FE_DOWNWARD); }});
	result.push_back({"round toward zero", [] { std::fesetround(FE_TOWARDZERO); }});
	return result;
}

/// The text for char and wchar_t, made in the changed environment
template <typename... Args>
std::pair<std::string, std::string> format_in(const environment_change& environment, std::string_view format_string, const Args&... args) {
	const default_environment_guard guard;
	environment.apply();
	return {format_at_runtime<char>(format_string, args...), format_at_runtime<wchar_t>(format_string, args...)};
}

struct format_case {
	const char* format_string;
	float_bits input;
	const char* expected;
};

/// Checks the exact text for both character types and in every float environment
void check_format(std::initializer_list<format_case> cases) {
	for (const environment_change& environment : environments()) {
		CAPTURE(environment.name);
		for (const auto& [format_string, input, expected] : cases) {
			CAPTURE(format_string);
			CAPTURE(input);
			const auto [narrow, wide] = format_in(environment, format_string, to_fp(input));
			CHECK(narrow == expected);
			CHECK(wide == expected);
		}
	}
}

template <typename CharT, typename... Args>
bool is_rejected(std::string_view format_string, const Args&... args) {
	try {
		(void)format_at_runtime<CharT>(format_string, args...);
		return false;
	} catch (const std::format_error&) {
		return true;
	}
}

/// A format string as a template argument
template <std::size_t size>
struct static_text {
	char data[size];

	consteval static_text(const char (&text)[size]) { std::copy(text, text + size, data); }
};

template <static_text text, typename... Args>
concept compiles = requires { typename std::bool_constant<(void(std::format_string<Args...>(text.data)), true)>; };

template <typename CharT>
struct comma_punctuation : std::numpunct<CharT> {
	CharT do_decimal_point() const override { return CharT(','); }
	CharT do_thousands_sep() const override { return CharT('.'); }
	std::string do_grouping() const override { return "\3"; }
};

constexpr float_bits negative_nan = -quiet_nan;
} // namespace

TEST_CASE("A format string is checked at compile time") {
	static_assert(std::formattable<fp, char> && std::formattable<fp, wchar_t>);

	CHECK(std::format("{}", fp(1.5f)) == "1.5");
	CHECK(std::format(L"{}", fp(1.5f)) == L"1.5");
	CHECK(std::format("{:+10.3f}|{:*^+#12.3LE}", fp(1.5f), fp(-1.5f)) == "    +1.500|*-1.500E+00*");
	CHECK(std::format("{:{}.{}f}", fp(1.5f), 8, 3) == "   1.500");
	CHECK(std::format(L"{0:{2}.{1}f}", fp(1.5f), 3, 8) == L"   1.500");
	CHECK(std::format("{::.1f}", std::vector{fp(1.f), fp(-2.f)}) == "[1.0, -2.0]");

	static_assert(compiles<"{:*<+#012.3Lf}", fp>);
	static_assert(compiles<"{:{}}", fp, int>);
	static_assert(!compiles<"{:d}", fp>);
	static_assert(!compiles<"{:x}", fp>);
	static_assert(!compiles<"{:s}", fp>);
	static_assert(!compiles<"{:.}", fp>);
	static_assert(!compiles<"{:.f}", fp>);
	static_assert(!compiles<"{:00}", fp>);
	static_assert(!compiles<"{:fL}", fp>);
	static_assert(!compiles<"{:#+}", fp>);
	static_assert(!compiles<"{:ab<5}", fp>);
	static_assert(!compiles<"{:ff}", fp>);
	static_assert(!compiles<"{:f", fp>);
	static_assert(!compiles<"{:{}}", fp>);
	static_assert(!compiles<"{:{1}}", fp>);
	static_assert(!compiles<"{0:{}}", fp, int>);
	static_assert(!compiles<"{:99999999999}", fp>);
}

TEST_CASE("The default format is the shortest text of the float") {
	check_format({
			{"{}", 0.f, "0"},
			{"{}", 1.f, "1"},
			{"{}", -2.5f, "-2.5"},
			{"{}", 0.1f, "0.1"},
			{"{}", 0.3f, "0.3"},
			{"{}", 3.14159274f, "3.1415927"},
			{"{}", 1234.5f, "1234.5"},
			{"{}", 100000.f, "1e+05"},
			{"{}", 16777216.f, "16777216"},
			{"{}", 1e-5f, "1e-05"},
			{"{}", -1.5e20f, "-1.5e+20"},
			{"{}", max_finite, "3.4028235e+38"},
			{"{}", min_normal, "1.1754944e-38"},
	});
}

TEST_CASE("Every format specification of float works") {
	check_format({
			{"{:f}", 1.5f, "1.500000"},
			{"{:F}", -1.5f, "-1.500000"},
			{"{:.0f}", 2.5f, "2"},
			{"{:.2f}", 0.1f, "0.10"},
			{"{:.10f}", 0.1f, "0.1000000015"},
			{"{:f}", max_finite, "340282346638528859811704183484516925440.000000"},
			{"{:e}", 1234.5f, "1.234500e+03"},
			{"{:.2E}", 1234.5f, "1.23E+03"},
			{"{:g}", 1234.5f, "1234.5"},
			{"{:g}", 1e10f, "1e+10"},
			{"{:G}", 1e10f, "1E+10"},
			{"{:.3g}", 1234.5f, "1.23e+03"},
			{"{:.3}", 0.1f, "0.1"},
			{"{:.3}", 1234.5f, "1.23e+03"},
			{"{:a}", 1.5f, "1.8p+0"},
			{"{:A}", 0.1f, "1.99999AP-4"},
			{"{:.2a}", 1.5f, "1.80p+0"},

			{"{:#}", 1.f, "1."},
			{"{:#.0f}", 3.f, "3."},
			{"{:#.0e}", 3.f, "3.e+00"},
			{"{:#g}", 1.f, "1.00000"},
			{"{:#a}", 1.f, "1.p+0"},

			{"{:+}", 1.5f, "+1.5"},
			{"{: }", 1.5f, " 1.5"},
			{"{:-}", 1.5f, "1.5"},
			{"{:+}", -1.5f, "-1.5"},
			{"{: }", -1.5f, "-1.5"},

			{"{:6}", 1.5f, "   1.5"},
			{"{:<6}", 1.5f, "1.5   "},
			{"{:^6}", 1.5f, " 1.5  "},
			{"{:>6}", 1.5f, "   1.5"},
			{"{:*^7}", -1.5f, "*-1.5**"},
			{"{:+<6}", 1.5f, "1.5+++"},
			{"{:<<6}", 1.5f, "1.5<<<"},
			{"{:0<6}", 1.5f, "1.5000"},
			{"{:2}", 1.5f, "1.5"},

			{"{:07}", 1.5f, "00001.5"},
			{"{:07}", -1.5f, "-0001.5"},
			{"{:+07}", 1.5f, "+0001.5"},
			{"{:<07}", 1.5f, "1.5    "},
			{"{:*>07}", 1.5f, "****1.5"},
			{"{:+010.3f}", 1.5f, "+00001.500"},
			{"{:*^+#12.3E}", -1.5f, "*-1.500E+00*"},
	});
}

TEST_CASE("Both zeros keep their sign in the text") {
	check_format({
			{"{}", -0.f, "-0"},
			{"{:+}", 0.f, "+0"},
			{"{:+}", -0.f, "-0"},
			{"{: }", -0.f, "-0"},
			{"{:+10.3f}", 0.f, "    +0.000"},
			{"{:+10.3f}", -0.f, "    -0.000"},
			{"{:010.3f}", -0.f, "-00000.000"},
			{"{:e}", -0.f, "-0.000000e+00"},
			{"{:#}", -0.f, "-0."},
			{"{:#.3g}", 0.f, "0.00"},
			{"{:a}", -0.f, "-0p+0"},
	});
}

TEST_CASE("The text of a subnormal does not depend on the flush modes") {
	check_format({
			{"{}", min_subnormal, "1e-45"},
			{"{}", -min_subnormal, "-1e-45"},
			{"{}", 0x0000'0002_bits, "3e-45"},
			{"{}", 0x0001'2345_bits, "1.04488e-40"},
			{"{}", 0x0040'0000_bits, "5.877472e-39"},
			{"{}", max_subnormal, "1.1754942e-38"},
			{"{:#}", min_subnormal, "1.e-45"},
			{"{:+010}", min_subnormal, "+00001e-45"},
			{"{:g}", min_subnormal, "1.4013e-45"},
			{"{:.20e}", min_subnormal, "1.40129846432481707092e-45"},
			{"{:.3E}", max_subnormal, "1.175E-38"},
			{"{:.50f}", -min_subnormal, "-0.00000000000000000000000000000000000000000000140130"},
			// The last digit is the end of the exact value
			{"{:.149f}", min_subnormal, "0.00000000000000000000000000000000000000000000140129846432481707092372958328991613128026194187651577175706828388979108268586060148663818836212158203125"},
	});
}

// The digits of {:a} for a subnormal are implementation defined, so there is no exact text
TEST_CASE("The hexadecimal text of a subnormal does not depend on the float environment") {
	for (const float_bits input : {min_subnormal, 0x0001'2345_bits, max_subnormal})
		for (const char* const format_string : {"{:a}", "{:.9a}", "{:#A}"}) {
			CAPTURE(input);
			CAPTURE(format_string);
			const std::string expected = format_at_runtime<char>(format_string, to_fp(input));
			CHECK(expected != format_at_runtime<char>(format_string, fp(0.f)));
			for (const environment_change& environment : environments()) {
				CAPTURE(environment.name);
				const auto [narrow, wide] = format_in(environment, format_string, to_fp(input));
				CHECK(narrow == expected);
				CHECK(wide == expected);
			}
		}
}

TEST_CASE("Infinity and NaN ignore the zero flag, the alternate form and the precision") {
	check_format({
			{"{}", infinity, "inf"},
			{"{}", -infinity, "-inf"},
			{"{}", quiet_nan, "nan"},
			{"{}", negative_nan, "-nan"},
			{"{}", 0x7fa0'0000_bits, "nan"},
			{"{:+}", infinity, "+inf"},
			{"{:+}", quiet_nan, "+nan"},
			{"{: }", quiet_nan, " nan"},
			{"{:F}", infinity, "INF"},
			{"{:E}", -infinity, "-INF"},
			{"{:G}", quiet_nan, "NAN"},
			{"{:A}", negative_nan, "-NAN"},
			{"{:a}", infinity, "inf"},
			{"{:+10.3f}", quiet_nan, "      +nan"},
			{"{:010}", -infinity, "      -inf"},
			{"{:010.3f}", quiet_nan, "       nan"},
			{"{:#.3g}", infinity, "inf"},
			{"{:*^+10.2e}", infinity, "***+inf***"},
			{"{:<6}", quiet_nan, "nan   "},
	});
}

TEST_CASE("The width and the precision can be arguments") {
	const fp value = 1.5f;
	CHECK(format_at_runtime<char>("{:{}}", value, 6) == "   1.5");
	CHECK(format_at_runtime<char>("{:.{}f}", value, 3u) == "1.500");
	CHECK(format_at_runtime<char>("{:*^{}.{}f}", value, 9ll, 3ull) == "**1.500**");
	CHECK(format_at_runtime<char>("{1:0{2}.{0}f}", 3, value, 8) == "0001.500");
	CHECK(format_at_runtime<wchar_t>("{:0{}.{}f}", value, 8, 3) == "0001.500");
	CHECK(format_at_runtime<char>("{:{}}", value, 0) == "1.5");
	CHECK(format_at_runtime<char>("{:.{}}", value, 0) == "2");
	CHECK(format_at_runtime<char>("{:{}.{}}", to_fp(infinity), 5, 0) == "  inf");

	CHECK(is_rejected<char>("{:{}}", value, -1));
	CHECK(is_rejected<char>("{:.{}}", value, -1ll));
	CHECK(is_rejected<char>("{:{}}", value, unsigned(INT_MAX) + 1));
	CHECK(is_rejected<char>("{:{}}", value, true));
	CHECK(is_rejected<char>("{:{}}", value, 'a'));
	CHECK(is_rejected<char>("{:{}}", value, 6.));
	CHECK(is_rejected<char>("{:{}}", value, value));
	CHECK(is_rejected<char>("{:{}}", value));
	CHECK(is_rejected<wchar_t>("{:.{}}", value, -1));
	// Also for a value that ignores the precision
	CHECK(is_rejected<char>("{:.{}}", to_fp(infinity), -1));
}

TEST_CASE("The fill can be any code point") {
	CHECK(std::format("{:\u00e9<6}", fp(-1.5f)) == "-1.5\u00e9\u00e9");
	CHECK(std::format("{:\u20ac^+7}", fp(1.5f)) == "\u20ac+1.5\u20ac\u20ac");
	CHECK(std::format("{:\U0001f600>4}", fp(1.5f)) == "\U0001f6001.5");
	CHECK(std::format(L"{:\u20ac^+7}", fp(1.5f)) == L"\u20ac+1.5\u20ac\u20ac");
	CHECK(std::format(L"{:\U0001f600>4}", fp(1.5f)) == L"\U0001f6001.5");
	CHECK(is_rejected<char>("{:\u00e9\u00e9<6}", fp(1.5f)));
}

TEST_CASE("The option L uses the locale") {
	const std::locale locale(std::locale(std::locale::classic(), new comma_punctuation<char>), new comma_punctuation<wchar_t>);
	const fp value = -1234567.5f;
	CHECK(std::format(locale, "{:.2Lf}", value) == "-1.234.567,50");
	CHECK(std::format(locale, L"{:.2Lf}", value) == L"-1.234.567,50");
	CHECK(std::format(locale, "{:L}", fp(1.5f)) == "1,5");
	CHECK(std::format(locale, "{:*^+15.1Lf}", -value) == "*+1.234.567,5**");
	CHECK(std::format(locale, "{:.2f}", value) == "-1234567.50");
	CHECK(std::format(locale, "{:5L}", to_fp(infinity)) == "  inf");
	CHECK(std::format("{:.2Lf}", value) == "-1234567.50");
}

TEST_CASE("The formatter keeps the float environment of the caller") {
	for (const environment_change& environment : environments()) {
		CAPTURE(environment.name);
		const default_environment_guard guard;
		environment.apply();
		const auto before = det_float::detail::read_float_control() & det_float::detail::float_control_mask;
		(void)std::format("{}", fp(1.5f));
		const auto after = det_float::detail::read_float_control() & det_float::detail::float_control_mask;
		std::fesetenv(FE_DFL_ENV);
		CHECK(after == before);
	}
}

namespace {
/// Every exponent with both signs. The odd step varies the significand
template <typename Function>
void for_each_sample(uint32_t step, Function function) {
	for (uint64_t bits = 0; bits <= std::numeric_limits<uint32_t>::max(); bits += step)
		if (det_float::isfinite(to_fp(float_bits(uint32_t(bits)))))
			function(float_bits(uint32_t(bits)));
}

/// Mismatches are rare, so the loops over many values do not run a CHECK for each value
struct mismatch_counter {
	uint32_t count = 0;

	void add(bool is_equal, std::string_view specification, float_bits input) {
		if (is_equal)
			return;
		if (count++ == 0)
			MESSAGE("First mismatch: ", std::string(specification), " ", input);
	}
};
} // namespace

TEST_CASE("The default format reads back as the same float") {
	mismatch_counter mismatches;
	for_each_sample(29'989, [&](float_bits input) {
		const std::string text = std::format("{}", to_fp(input));
		mismatches.add(bits_of(std::strtof(text.c_str(), nullptr)) == input, text, input);
	});
	CHECK(mismatches.count == 0);
}

TEST_CASE("The text is the same as for float" * doctest::skip(is_fast_math)) {
	mismatch_counter mismatches;
	for_each_sample(29'989, [&](float_bits input) {
		char shortest[32];
		const auto end = std::to_chars(shortest, shortest + sizeof(shortest), std::bit_cast<float>(input.value)).ptr;
		mismatches.add(std::format("{}", to_fp(input)) == std::string_view(shortest, end), "to_chars", input);
	});

	constexpr std::string_view specifications[] = {
			"{}",
			"{:+}",
			"{: 20}",
			"{:020}",
			"{:*<20}",
			"{:-^+#20}",
			"{:.0}",
			"{:#.3}",
			"{:L}",
			"{:a}",
			"{:.0a}",
			"{:+#030.4A}",
			"{:e}",
			"{:.0e}",
			"{:#.0E}",
			"{:_^30.12e}",
			"{:f}",
			"{:.0f}",
			"{:#.0F}",
			"{:+060.3f}",
			"{:.100f}",
			"{:g}",
			"{:#g}",
			"{:.0g}",
			"{:#.12G}",
			"{:<025.9Lg}",
	};
	for (const std::string_view specification : specifications)
		for_each_sample(1'999'993, [&](float_bits input) {
			const float reference = std::bit_cast<float>(input.value);
			const fp value = to_fp(input);
			mismatches.add(format_at_runtime<char>(specification, value) == format_at_runtime<char>(specification, reference), specification, input);
			mismatches.add(format_at_runtime<wchar_t>(specification, value) == format_at_runtime<wchar_t>(specification, reference), specification, input);
		});
	CHECK(mismatches.count == 0);
}

TEST_CASE("The formatter rejects the same format strings as that of float") {
	constexpr std::string_view alphabet = "{}<^>*+- #0159.LaAeEfFgGdx";
	uint32_t state = 1;
	mismatch_counter mismatches;
	for (int i = 0; i < 20'000; ++i) {
		std::string format_string = "{0:";
		for (uint32_t length = i % 6; length != 0; --length) {
			state = state * 1'664'525 + 1'013'904'223;
			format_string += alphabet[(state >> 16) % alphabet.size()];
		}
		format_string += '}';
		mismatches.add(is_rejected<char>(format_string, fp(1.5f)) == is_rejected<char>(format_string, 1.5f), format_string, 1.5f);
	}
	CHECK(mismatches.count == 0);
}
