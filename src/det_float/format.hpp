// Project: det-float, File: src/det_float/format.hpp

// Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
// This file is licensed under The 3-Clause BSD License, with full text available in the LICENSE file.
// Contributors: Bobula Dalma

#pragma once

#include <det_float/environment.hpp>
#include <det_float/ieee_float_inline_asm.hpp>
#include <det_float/traits.hpp>

#include <algorithm>
#include <array>
#include <bit>
#include <cfenv>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <format>
#include <locale>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

namespace det_float::detail {
/// The calling thread has the default float environment during the lifetime of this object
class default_environment_scope {
	std::fenv_t previous;
	bool has_previous; // Reading and writing the whole environment takes longer than formatting a number

public:
	default_environment_scope() noexcept : has_previous(!is_default_float_environment()) {
		if (has_previous) {
			std::fegetenv(&previous);
			std::fesetenv(FE_DFL_ENV);
		}
	}
	default_environment_scope(const default_environment_scope&) = delete;
	default_environment_scope& operator=(const default_environment_scope&) = delete;
	~default_environment_scope() {
		if (has_previous)
			std::fesetenv(&previous);
	}
};

enum class format_count_source {
	none,
	literal,
	argument,
};

/// A width or a precision
struct format_count {
	format_count_source source = format_count_source::none;
	/// The number itself, or the index of the format argument that holds it
	std::size_t value = 0;
};

/// The formatter of std for float is a template, so fast math breaks it for -0, infinity and NaN. This class gives it only
/// positive finite numbers, and writes the sign, infinity, NaN and the padding itself
template <typename fp, typename CharT>
class float_formatter {
	using parse_context = std::basic_format_parse_context<CharT>;
	using parse_iterator = typename parse_context::iterator;

	static constexpr std::size_t max_fill_size = 4; // The longest code point in UTF-8

	std::array<CharT, max_fill_size> fill = {CharT(' ')};
	std::size_t fill_size = 1;
	/// '<', '^' or '>'. 0 when unset
	CharT align = 0;
	/// The sign of a positive number: '+' or ' '. 0 when it has none
	CharT positive_sign = 0;
	bool has_zero_flag = false;
	bool is_uppercase = false;
	format_count width;
	format_count precision;
	/// The format string for std, with the precision as an argument, such as "{:#.{}Lf}". Ends with 0
	std::array<CharT, sizeof("{:#.{}Lf}")> number_format = {CharT('{'), CharT('}')};

public:
	constexpr parse_iterator parse(parse_context& context) {
		parse_iterator current = context.begin();
		const parse_iterator end = context.end();

		parse_iterator fill_end = current;
		if (current != end && *current != CharT('{') && *current != CharT('}'))
			fill_end = end_of_code_point(current, end);
		if (parse_iterator after_fill = fill_end; accept_one_of(after_fill, end, "<^>") != 0) {
			fill_size = std::size_t(fill_end - current);
			std::copy(current, fill_end, fill.begin());
			current = fill_end;
		}
		align = accept_one_of(current, end, "<^>");

		if (accept_one_of(current, end, "-") == 0)
			positive_sign = accept_one_of(current, end, "+ ");
		const bool has_alternate_form = accept_one_of(current, end, "#") != 0;
		has_zero_flag = accept_one_of(current, end, "0") != 0;

		if (current != end && *current == CharT('0'))
			throw std::format_error("The width of a float must not start with 0");
		width = parse_count(context, current);
		if (accept_one_of(current, end, ".") != 0) {
			precision = parse_count(context, current);
			if (precision.source == format_count_source::none)
				throw std::format_error("The precision of a float must have a number after the point");
		}

		const bool is_localized = accept_one_of(current, end, "L") != 0;
		const CharT type = accept_one_of(current, end, "aAeEfFgG");
		is_uppercase = type >= CharT('A') && type <= CharT('G');
		if (current != end && *current != CharT('}'))
			throw std::format_error("The format specification is not valid for a float");

		number_format = {};
		auto number_format_end = number_format.begin();
		const auto append = [&](std::string_view text) { number_format_end = std::copy(text.begin(), text.end(), number_format_end); };
		append("{:");
		if (has_alternate_form)
			append("#");
		if (precision.source != format_count_source::none)
			append(".{}");
		if (is_localized)
			append("L");
		if (type != 0)
			*number_format_end++ = type;
		append("}");
		return current;
	}

	template <typename Context>
	typename Context::iterator format(fp value, Context& context) const {
		using traits = fp_traits<fp>;
		const uint32_t bits = value.to_bits();
		const uint32_t magnitude_bits = bits & ~traits::sign_mask;
		const bool is_finite = magnitude_bits < traits::exponent_mask;
		const CharT sign = bits != magnitude_bits ? CharT('-') : positive_sign;

		const std::size_t min_size = count_value(width, context);
		const int number_precision = count_value(precision, context);

		std::basic_string<CharT> text;
		if (is_finite) {
			text = format_magnitude(std::bit_cast<float>(magnitude_bits), number_precision, context.locale());
		} else {
			const bool is_nan = magnitude_bits > traits::exponent_mask;
			const std::string_view name = is_uppercase ? (is_nan ? "NAN" : "INF") : (is_nan ? "nan" : "inf");
			text.assign(name.begin(), name.end());
		}

		const std::size_t size = text.size() + (sign != 0 ? 1 : 0);
		const std::size_t padding = min_size > size ? min_size - size : 0;
		const bool pads_with_zeros = has_zero_flag && align == 0 && is_finite;
		const std::size_t zero_count = pads_with_zeros ? padding : 0;
		const std::size_t fill_count = padding - zero_count;
		std::size_t fill_count_before = fill_count;
		if (align == CharT('<'))
			fill_count_before = 0;
		else if (align == CharT('^'))
			fill_count_before = fill_count / 2;

		auto out = write_fill(context.out(), fill_count_before);
		if (sign != 0)
			*out++ = sign;
		out = std::fill_n(std::move(out), zero_count, CharT('0'));
		out = std::copy(text.begin(), text.end(), std::move(out));
		return write_fill(std::move(out), fill_count - fill_count_before);
	}

private:
	/// Supports UTF-8, UTF-16, UTF-32 and character sets with one byte for each character
	[[nodiscard]] static constexpr parse_iterator end_of_code_point(parse_iterator begin, parse_iterator end) noexcept {
		std::size_t max_size = 1;
		if constexpr (std::same_as<CharT, char>) {
			const int lead_byte_size = std::countl_one(static_cast<unsigned char>(*begin));
			if (lead_byte_size >= 2 && std::size_t(lead_byte_size) <= max_fill_size)
				max_size = std::size_t(lead_byte_size);
		} else if (*begin >= 0xd800 && *begin < 0xdc00) {
			max_size = 2;
		}

		parse_iterator current = begin + 1;
		for (std::size_t size = 1; size < max_size && current != end; ++size, ++current) {
			const auto unit = static_cast<uint32_t>(*current);
			const bool continues_code_point = std::same_as<CharT, char> ? (unit & 0xc0) == 0x80 : unit >= 0xdc00 && unit < 0xe000;
			if (!continues_code_point)
				break;
		}
		return current;
	}

	/// Moves past the next character when it is a candidate, and returns it. Returns 0 otherwise
	static constexpr CharT accept_one_of(parse_iterator& current, parse_iterator end, std::string_view candidates) noexcept {
		if (current != end)
			for (const char candidate : candidates)
				if (*current == CharT(candidate)) {
					++current;
					return CharT(candidate);
				}
		return 0;
	}

	[[nodiscard]] static constexpr bool is_digit(CharT character) noexcept {
		return character >= CharT('0') && character <= CharT('9');
	}

	static constexpr std::size_t parse_number(parse_iterator& current, parse_iterator end) {
		uint64_t number = 0;
		for (; current != end && is_digit(*current); ++current) {
			number = number * 10 + uint64_t(*current - CharT('0'));
			if (!std::in_range<int>(number))
				throw std::format_error("A number in the format specification is too large");
		}
		return std::size_t(number);
	}

	static constexpr format_count parse_count(parse_context& context, parse_iterator& current) {
		const parse_iterator end = context.end();
		if (current != end && is_digit(*current))
			return {format_count_source::literal, parse_number(current, end)};
		if (accept_one_of(current, end, "{") == 0)
			return {};

		std::size_t index = 0;
		if (current != end && is_digit(*current)) {
			if (accept_one_of(current, end, "0") == 0)
				index = parse_number(current, end);
			context.check_arg_id(index);
		} else {
			index = context.next_arg_id();
		}
		if (accept_one_of(current, end, "}") == 0)
			throw std::format_error("The index of a width or precision argument is not valid");
		// Clang cannot compile this check of libstdc++, not even in a format string for float. The type is then checked at run time
#if !(defined(__clang__) && defined(__GLIBCXX__))
		if constexpr (requires { context.check_dynamic_spec_integral(index); })
			context.check_dynamic_spec_integral(index);
#endif
		return {format_count_source::argument, index};
	}

	template <typename Context>
	[[nodiscard]] static int count_value(format_count count, Context& context) {
		if (count.source != format_count_source::argument)
			return int(count.value);

		const auto to_int = []<typename T>(const T& value) -> int {
			if constexpr (std::same_as<T, int> || std::same_as<T, unsigned> || std::same_as<T, long long> || std::same_as<T, unsigned long long>)
				if (value >= 0 && std::in_range<int>(value))
					return int(value);
			throw std::format_error("A width or precision argument must be an integer from 0 to the largest int");
		};
		const auto argument = context.arg(count.value);
		if constexpr (requires { argument.visit(to_int); })
			return argument.visit(to_int);
		else // Before C++26
			return std::visit_format_arg(to_int, argument);
	}

	/// The text of std for a number without a sign. Without a precision in the specification, it ignores the parameter
	[[nodiscard]] std::basic_string<CharT> format_magnitude(float magnitude, int number_precision, const std::locale& locale) const {
		using context = std::conditional_t<std::same_as<CharT, char>, std::format_context, std::wformat_context>;
		// std gives "0" for a subnormal when the CPU flushes subnormals to zero
		const default_environment_scope environment;
		return std::vformat(locale, std::basic_string_view<CharT>(number_format.data()), std::make_format_args<context>(magnitude, number_precision));
	}

	template <typename Output>
	[[nodiscard]] Output write_fill(Output out, std::size_t count) const {
		for (; count != 0; --count)
			out = std::copy_n(fill.begin(), fill_size, std::move(out));
		return out;
	}
};
} // namespace det_float::detail

/// Accepts the format specifications of float. The text does not depend on the compiler flags and the float environment
template <typename CharT>
	requires(std::same_as<CharT, char> || std::same_as<CharT, wchar_t>)
struct std::formatter<det_float::ieee_float_inline_asm, CharT> : det_float::detail::float_formatter<det_float::ieee_float_inline_asm, CharT> {
};
