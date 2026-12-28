// Project: det-float, File: src/det_float/traits.hpp

// Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
// This file is licensed under The 3-Clause BSD License, with full text available in the LICENSE file.
// Contributors: Sherry Ignatchenko, Serhii Iliukhin, Dmytro Ivanchykhin, Bobula Dalma

#pragma once

#include <concepts>
#include <cstdint>

namespace det_float {
namespace detail {
/// The integers that a float class converts to
template <typename T>
concept convertible_integer = std::integral<T> && !std::same_as<T, bool> && sizeof(T) <= sizeof(int64_t);
} // namespace detail

/// The layout of a float class, for the math functions. Each float class specializes it.
/// The class also needs from_bits, to_bits, and the arithmetic and comparison operators. They must not throw, because the
/// math functions are noexcept.
/// intermediate_type is a deterministic type with at least the precision and the exponent range of double, for
/// calculations that need more than fp. It converts from float, double and int64_t, has the operators + - * /, to_float,
/// which rounds to nearest, and to_bits, which gives the bits of the double.
/// sqrt(fp) is optional: a CPU instruction that rounds to nearest. The math function sqrt uses it at run time
template <typename fp>
struct fp_traits;
} // namespace det_float
