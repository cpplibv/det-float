// Project: det-float, File: src/det_float/detail/guidelines.hpp

// Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
// This file is licensed under The 3-Clause BSD License, with full text available in the LICENSE file.
// Contributors: Sherry Ignatchenko, Guy Davidson, Dmytro Ivanchykhin, Victor Istomin, Marcos Bracco, Vladyslav Merais, Bobula Dalma

#pragma once

#include <cassert>

/**
 ASSUMERT conveys an idea that in Debug, we check the condition - but at Release, we allow compiler to rely on
 _exactly_ the same condition, which allows it to generate **potentially faster code** for Release.

 in general, we should replace assert()'s with ASSUMERT()'s throughout the whole codebase.

 A constant expression that violates the condition does not compile, in Debug and in Release.
 */
#ifndef NDEBUG
#	define DET_FLOAT_ASSUMERT(expr) assert(expr)
#else
#	if __has_cpp_attribute(assume)
#		define DET_FLOAT_ASSUME(expr) [[assume(expr)]]
#	else // MSVC
#		define DET_FLOAT_ASSUME(expr) __assume(expr)
#	endif

namespace det_float::detail {
/// Not constexpr on purpose: a constant expression that calls it does not compile, and the error shows this name
inline void constant_expression_violates_a_requirement() noexcept {}
} // namespace det_float::detail

// The compiler can ignore a false assumption in a constant expression, and MSVC does, so the macro checks it there
#	define DET_FLOAT_ASSUMERT(expr)                                                   \
		do {                                                                           \
			if consteval {                                                             \
				if (!(expr))                                                           \
					::det_float::detail::constant_expression_violates_a_requirement(); \
			} else {                                                                   \
				DET_FLOAT_ASSUME(expr);                                                \
			}                                                                          \
		} while (false)
#endif
