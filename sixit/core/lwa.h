/*
Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
This file is licensed under The 3-Clause BSD License, with full text available at the end of the file.
Contributors: Sherry Ignatchenko, Dmytro Ivanchykhin, Victor Istomin, Bobula Dalma
*/

/** \file lwa.h
\brief **sixit/lwa.h**: LWA stands for 'Legacy WorkArounds', the aim is to provide temporary replacements for those language/library features, which are not provided by not-so-recent compilers.
 
 One IMPORTANT requirement is that these replacements are indeed _temporary_: as soon as we see that the feature is officially supported (using respective feature macro) - we fall back to it.
 
 In addition, we ensure that there is an obvious 1:1 correspondence between 'legacy' (LWA) syntax and standard C++ constructs.
 */

#ifndef sixit_core_lwa_h_included
#define sixit_core_lwa_h_included

#include "sixit/core/core.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <type_traits>
static_assert( sizeof(uint32_t) == 4 ); // for avoidance of any doubt

#if defined(__has_include) && __has_include(<version>) 
#   include <version>   // for feature-test macros
#endif

#ifdef __cpp_lib_bit_cast
#  include <bit>
#endif // __cpp_lib_bit_cast

namespace sixit::lwa {

// bit cast
template<class To, class From>
constexpr To bit_cast(const From& from)
{
#ifdef __cpp_lib_bit_cast
    return std::bit_cast<To, From>( from );
#else
    static_assert(sizeof(To) == sizeof(From));
    static_assert(std::is_trivially_copyable<To>::value);
    static_assert(std::is_trivially_copyable<From>::value);
    
    if constexpr( alignof(From) >= alignof(To) )
    {
        To to;
        memcpy(&to, &from, sizeof(To));
        return to;
    }
    else
    {
        union U
        {
            From ff;
            To tt;
        } u;
        u.ff = from;
        return u.tt;
    }
#endif // __cpp_lib_bit_cast
}

// literal helpers
template<uint32_t charCnt, typename Char = char>
struct string_literal_helper
{
    Char str[charCnt]{};
    constexpr string_literal_helper(const Char (&s)[charCnt])
    {
        std::copy_n(s, charCnt, str);
    }
    constexpr operator const Char*() const
    {
        return str;
    }
};
template <class T>
class floating_const_helper {
public:
    using value_type      = T;    
    constexpr floating_const_helper( T f ) { _Elem = f; }
    constexpr T val() const { return _Elem; }
    T _Elem;
};

#ifdef __has_cpp_attribute
#  if __has_cpp_attribute(assume)
#    define SIXIT_LWA_ASSUME(expr) [[assume(expr)]]
#  endif
#endif

#ifndef SIXIT_LWA_ASSUME
#  if defined(SIXIT_COMPILER_ANY_CLANG)
#    define SIXIT_LWA_ASSUME(expr) __builtin_assume(expr)
#  elif defined(SIXIT_COMPILER_GCC)
#    define SIXIT_LWA_ASSUME(expr) if (expr) {} else { __builtin_unreachable(); }
#  elif defined(SIXIT_COMPILER_MSVC)
#    define SIXIT_LWA_ASSUME(expr) __assume(expr)
#  endif
#endif

} // sixit::lwa

#endif //sixit_core_lwa_h_included

/*
The 3-Clause BSD License

Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.

Contributors: Sherry Ignatchenko, Dmytro Ivanchykhin, Victor Istomin, Bobula Dalma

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
