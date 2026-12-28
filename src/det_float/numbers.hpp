// Project: det-float, File: src/det_float/numbers.hpp

// Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
// This file is licensed under The 3-Clause BSD License, with full text available in the LICENSE file.
// Contributors: Sherry Ignatchenko, Dmytro Ivanchykhin, Marcos Bracco, Bobula Dalma

#pragma once

#include <det_float/traits.hpp>

#include <numbers>

namespace det_float {

template <typename T>
concept deterministic_fp = requires { sizeof(fp_traits<T>); };

template <deterministic_fp T>
struct e_t {
	static constexpr T value = std::numbers::e_v<float>;
};
template <typename FPT>
inline constexpr FPT e_v = e_t<FPT>::value;

template <deterministic_fp T>
struct log2e_t {
	static constexpr T value = std::numbers::log2e_v<float>;
};
template <typename FPT>
inline constexpr FPT log2e_v = log2e_t<FPT>::value;

template <deterministic_fp T>
struct log10e_t {
	static constexpr T value = std::numbers::log10e_v<float>;
};
template <typename FPT>
inline constexpr FPT log10e_v = log10e_t<FPT>::value;

template <deterministic_fp T>
struct pi_t {
	static constexpr T value = std::numbers::pi_v<float>;
};
template <typename FPT>
inline constexpr FPT pi_v = pi_t<FPT>::value;

template <deterministic_fp T>
struct inv_pi_t {
	static constexpr T value = std::numbers::inv_pi_v<float>;
};
template <typename FPT>
inline constexpr FPT inv_pi_v = inv_pi_t<FPT>::value;

template <deterministic_fp T>
struct inv_sqrtpi_t {
	static constexpr T value = std::numbers::inv_sqrtpi_v<float>;
};
template <typename FPT>
inline constexpr FPT inv_sqrtpi_v = inv_sqrtpi_t<FPT>::value;

template <deterministic_fp T>
struct ln2_t {
	static constexpr T value = std::numbers::ln2_v<float>;
};
template <typename FPT>
inline constexpr FPT ln2_v = ln2_t<FPT>::value;

template <deterministic_fp T>
struct ln10_t {
	static constexpr T value = std::numbers::ln10_v<float>;
};
template <typename FPT>
inline constexpr FPT ln10_v = ln10_t<FPT>::value;

template <deterministic_fp T>
struct sqrt2_t {
	static constexpr T value = std::numbers::sqrt2_v<float>;
};
template <typename FPT>
inline constexpr FPT sqrt2_v = sqrt2_t<FPT>::value;

template <deterministic_fp T>
struct sqrt3_t {
	static constexpr T value = std::numbers::sqrt3_v<float>;
};
template <typename FPT>
inline constexpr FPT sqrt3_v = sqrt3_t<FPT>::value;

template <deterministic_fp T>
struct inv_sqrt3_t {
	static constexpr T value = std::numbers::inv_sqrt3_v<float>;
};
template <typename FPT>
inline constexpr FPT inv_sqrt3_v = inv_sqrt3_t<FPT>::value;

template <deterministic_fp T>
struct egamma_t {
	static constexpr T value = std::numbers::egamma_v<float>;
};
template <typename FPT>
inline constexpr FPT egamma_v = egamma_t<FPT>::value;

template <deterministic_fp T>
struct phi_t {
	static constexpr T value = std::numbers::phi_v<float>;
};
template <typename FPT>
inline constexpr FPT phi_v = phi_t<FPT>::value;

} // namespace det_float
