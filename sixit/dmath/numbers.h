/*
Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
This file is licensed under The 3-Clause BSD License, with full text available at the end of the file.
Contributors: Sherry Ignatchenko, Dmytro Ivanchykhin, Marcos Bracco, Bobula Dalma
*/

#ifndef sixit_dmath_numbers_h_included
#define sixit_dmath_numbers_h_included

#include "sixit/dmath/traits.h"

#include <numbers>

namespace sixit::dmath::numbers {

template <typename T>
concept deterministic_fp = fp_traits<T>::is_valid_fp;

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

} // namespace sixit::dmath::numbers

#endif // sixit_dmath_numbers_h_included

/*
The 3-Clause BSD License

Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.

Contributors: Sherry Ignatchenko, Dmytro Ivanchykhin, Marcos Bracco, Bobula Dalma

Redistribution and use in source and binary forms, with or without modification,
are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice,
this list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright notice,
this list of conditions and the following disclaimer in the documentation
and/or other materials provided with the distribution.

3. Neither the name of the copyright holder nor the names of its contributors
may be used to endorse or promote products derived from this software
without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
(INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED
AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/
