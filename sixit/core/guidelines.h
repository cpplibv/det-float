/*
Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
This file is licensed under The 3-Clause BSD License, with full text available at the end of the file.
Contributors: Sherry Ignatchenko, Guy Davidson, Dmytro Ivanchykhin, Victor Istomin, Marcos Bracco, Vladyslav Merais, Bobula Dalma
*/

#ifndef sixit_core_guidelines_h_included
#define sixit_core_guidelines_h_included

#include <assert.h>
#include <cstring>
#include <limits>
#include <type_traits>

#include "sixit/core/lwa.h"

/**
 ASSUMERT conveys an idea that in Debug, we check the condition - but at Release, we allow compiler to rely on
 _exactly_ the same condition, which allows it to generate **potentially faster code** for Release.
 
 in general, we should replace assert()'s with ASSUMERT()'s throughout the whole codebase.
 */
#ifdef NDEBUG
#  define SIXIT_ASSUMERT(expr) SIXIT_LWA_ASSUME(expr)
#else
#  define SIXIT_ASSUMERT(expr) assert(expr)
#endif

namespace sixit::guidelines
{
template <typename OutputT>
constexpr bool is_representable(auto value)
{
    using InputT = decltype(value);
    if constexpr (std::is_signed_v<InputT> && !std::is_signed_v<OutputT>)
    { // Sadly, std::cmp_* doesn't admit char, so int8_t and uint8_t are excluded.
        return value >= 0 && unsigned(value) <= std::numeric_limits<OutputT>::max();
    }
    if constexpr (!std::is_signed_v<InputT> && std::is_signed_v<OutputT>)
    { // Sadly, std::cmp_* doesn't admit char, so int8_t and uint8_t are excluded.
        return signed(value) <= std::numeric_limits<OutputT>::max() && signed(value) >= 0;
    }
    if constexpr (std::is_signed_v<InputT> == std::is_signed_v<OutputT>)
    {
        return value <= std::numeric_limits<OutputT>::max() && value >= std::numeric_limits<OutputT>::lowest();
    }
}

/**
 * \brief Cast between signed and unsigned representation, or to a narrower type, or both.
 
 * The input type and the output type MUST be different.
 * The input type MUST NOT be narrower than the output type.
 * The input type and the output type both MUST be integral.
 * Unnecessary casts are unsupported
 */
template <typename OutputT>
constexpr OutputT narrow_cast(auto value)
{
    using InputT = decltype(value);
    static_assert(!std::is_same_v<std::remove_cv_t<InputT>, std::remove_cv_t<OutputT>> &&
                    (std::is_unsigned_v<InputT> ^ std::is_unsigned_v<OutputT> ||
                     sizeof(OutputT) != sizeof(InputT)),
                  "narrow_cast: the input type and the output type should be different.");
    static_assert(sizeof(OutputT) <= sizeof(InputT),
                  "narrow_cast: the input type should not be narrower than the output type.");
    static_assert(std::is_integral_v<InputT> && std::is_integral_v<OutputT>,
                  "narrow_cast: the input type and the output type should both be integral.\n"
                  "    Consider using precision_cast or round/trunc/floor/ceil_cast.");
    assert(is_representable<OutputT>(value) &&
           "narrow_cast: casting to a type which cannot represent the source value.");
    return static_cast<OutputT>(value);
}

/**
  \brief TODO: to be replaced with our own version based on sixit::lwa::bit_cast<>
 
  suggested differences from sixit::lwa::bit_cast<> (and from std::bit_cast<>):
  - ONLY same size
  - EXPLICIT PROHIBITION on casting pointers to pointers (it is a common mistake to think that simple replacement of reinterpret_cast to bit_cast will magically
      make things better)
  - that's it; non-arithmetic types should also be ok
*/
template <class T, class U>
T bit_cast(const U& u)
{
    // mb: for now very restrictive
    //  only on arithmetic types and
    //  only between types of the same size
    static_assert(sizeof(T) == sizeof(U));
    static_assert(std::is_arithmetic<T>::value);
    static_assert(std::is_arithmetic<U>::value);

    T t;
    memcpy(&t, &u, sizeof(T));
    return t;
}

} // namespace sixit::guidelines

#endif //sixit_core_guidelines_h_included

/*
The 3-Clause BSD License

Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.

Contributors: Sherry Ignatchenko, Guy Davidson, Dmytro Ivanchykhin, Marcos Bracco, Victor Istomin, Vladyslav Merais, Bobula Dalma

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
