// Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
// This file is licensed under The 3-Clause BSD License, with full text available in the LICENSE file.
// Contributors: Sherry Ignatchenko, Guy Davidson, Dmytro Ivanchykhin, Victor Istomin, Marcos Bracco, Vladyslav Merais, Bobula Dalma

#pragma once

#include <det_float/detail/lwa.hpp>

#include <cassert>

/**
 ASSUMERT conveys an idea that in Debug, we check the condition - but at Release, we allow compiler to rely on
 _exactly_ the same condition, which allows it to generate **potentially faster code** for Release.

 in general, we should replace assert()'s with ASSUMERT()'s throughout the whole codebase.
 */
#ifdef NDEBUG
#	define DET_FLOAT_ASSUMERT(expr) DET_FLOAT_LWA_ASSUME(expr)
#else
#	define DET_FLOAT_ASSUMERT(expr) assert(expr)
#endif
