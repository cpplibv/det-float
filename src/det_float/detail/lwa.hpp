// Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
// This file is licensed under The 3-Clause BSD License, with full text available in the LICENSE file.
// Contributors: Sherry Ignatchenko, Dmytro Ivanchykhin, Victor Istomin, Bobula Dalma

/** \file lwa.hpp
\brief **det_float/detail/lwa.hpp**: LWA stands for 'Legacy WorkArounds', the aim is to provide temporary replacements for those language/library features, which are not provided by not-so-recent compilers.

 One IMPORTANT requirement is that these replacements are indeed _temporary_: as soon as we see that the feature is officially supported (using respective feature macro) - we fall back to it.

 In addition, we ensure that there is an obvious 1:1 correspondence between 'legacy' (LWA) syntax and standard C++ constructs.
 */

#pragma once

#if __has_cpp_attribute(assume)
#	define DET_FLOAT_LWA_ASSUME(expr) [[assume(expr)]]
#else // MSVC
#	define DET_FLOAT_LWA_ASSUME(expr) __assume(expr)
#endif
