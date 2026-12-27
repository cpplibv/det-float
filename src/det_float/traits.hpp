// Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
// This file is licensed under The 3-Clause BSD License, with full text available in the LICENSE file.
// Contributors: Sherry Ignatchenko, Serhii Iliukhin, Dmytro Ivanchykhin, Bobula Dalma

#pragma once

namespace det_float {
/// The layout of a float class, for the math functions. Each float class specializes it.
/// The class also needs from_bits, to_bits, and the arithmetic and comparison operators. They must not throw, because the
/// math functions are noexcept
template <typename fp>
struct fp_traits;
} // namespace det_float
