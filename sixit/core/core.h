/*
Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
This file is licensed under The 3-Clause BSD License, with full text available at the end of the file.
Contributors: Sherry Ignatchenko, Dmytro Ivanchykhin, Marcos Bracco, Bobula Dalma
*/

#ifndef sixit_core_core_h_included
#define sixit_core_core_h_included

#include <climits> // for CHAR_BIT

static_assert(CHAR_BIT == 8);
static_assert(sizeof(char) == 1);

//COMPILER
#ifdef _MSC_VER
#   define SIXIT_COMPILER_MSVC _MSC_VER
#elif defined(__GNUC__)
#   ifdef __clang__
#       define SIXIT_COMPILER_ANY_CLANG
#       ifdef __apple_build_version__
#           define SIXIT_COMPILER_APPLE_CLANG ( (__apple_build_version__) / 10000 )
#       else
#           define SIXIT_COMPILER_VANILLA_CLANG ( (__clang_major__) * 100 + __clang_minor__)
#       endif// __apple_build_version__
#   else
//      !__clang__, probably "pure" GCC
#       define SIXIT_COMPILER_GCC ( (__GNUC__) * 100 + __GNUC_MINOR__)
#   endif

#   define SIXIT_COMPILER_ANY_CLANG_OR_GCC
#   define SIXIT_COMPILER_ANY_GCC_OR_CLANG
#else
#   define SIXIT_COMPILER_UNKNOWN
#endif

//CPU
#if defined(__X86_64__) || defined(__X86_64) || defined(__amd64__) || defined(__amd64) || defined(_M_X64)
#  define SIXIT_CPU_X64
static_assert(sizeof(void*) == 8);
#elif defined(__i386__) || defined(i386) || defined(__i386) || defined(__I86__) || defined(_M_IX86)
#  define SIXIT_CPU_X86
static_assert(sizeof(void*) == 4);
#elif defined(__arm64) || defined(arm64) || defined(__aarch64__)
#  define SIXIT_CPU_ARM64
static_assert(sizeof(void*) == 8);
#elif defined(__riscv)
#  if __riscv_xlen == 64
#    define SIXIT_CPU_RISCV64
static_assert(sizeof(void*) == 8);
#  elif __riscv_xlen == 32
#    define SIXIT_CPU_RISCV32
static_assert(sizeof(void*) == 4);
#  endif
#elif defined(__EMSCRIPTEN__)
#  if defined(__wasm32__) || defined(__wasm32)
#    define SIXIT_CPU_WASM32
static_assert(sizeof(void*) == 4);
#  elif defined(__wasm64__) || defined(__wasm64)
#    define SIXIT_CPU_WASM64
static_assert(sizeof(void*) == 8);
#  else
#    define SIXIT_CPU_UNKNOWN
#  endif
#else
#  define SIXIT_CPU_UNKNOWN
#endif

// !!!NO COMPILER-SPECIFIC #defines PAST THIS POINT!!!

//we will have to warn here and there, so let's define a way of doing it as early as possible
#define SIXIT_INTERNAL_STRINGIFY_IMPL(x) #x
#define SIXIT_INTERNAL_STRINGIFY(x) SIXIT_INTERNAL_STRINGIFY_IMPL(x)

//SIXIT_WARNING - inspired by https://stackoverflow.com/a/1911632/4947867
//#pragma message SIXIT_WARNING("") are to be replaced with #warning
//                THROUGHOUT ALL THE CODE as soon as MSVC implements P2437R1
#ifdef SIXIT_COMPILER_ANY_CLANG_OR_GCC
#  define SIXIT_WARNING(msg) ("SIXIT_WARNING: " msg)
#elif defined(SIXIT_COMPILER_MSVC)
#  define SIXIT_WARNING(msg) (__FILE__ "(" SIXIT_INTERNAL_STRINGIFY(__LINE__) ") : SIXIT_WARNING: " msg)
#else //unknown compiler
#  define SIXIT_WARNING(msg) ("SIXIT_WARNING: " msg)
#endif

//warnings about untested compilers
#ifdef SIXIT_COMPILER_VANILLA_CLANG
#  if SIXIT_COMPILER_VANILLA_CLANG < 1200
#    pragma message SIXIT_WARNING("we do not test our code on mainstream Clang under 12.0")
#  endif
#elif defined(SIXIT_COMPILER_APPLE_CLANG)
#  if SIXIT_COMPILER_VANILLA_CLANG < 1300
#    pragma message SIXIT_WARNING("we do not test our code on Apple Clang under 13.0")
#  endif
#elif defined(SIXIT_COMPILER_GCC)
#  if SIXIT_COMPILER_GCC < 1003
#    pragma message SIXIT_WARNING("we do not test our code on GCC under 10.3")
#  endif
#elif defined(SIXIT_COMPILER_MSVC)
#  if SIXIT_COMPILER_MSVC < 1928
#    pragma message SIXIT_WARNING("we do not test our code on MSVC under 19.28")
#  endif
#else
#  define SIXIT_COMPILER_UNKNOWN
#pragma message SIXIT_WARNING("unknown compiler. HIC SVNT LEONES")
#endif

//warnings about unsupported platforms
#ifdef SIXIT_CPU_UNKNOWN
#  error unknown/unsupported CPU
#elif defined(SIXIT_CPU_WASM64)
#  pragma message SIXIT_WARNING("we do not test our code for wasm64 which is barely supported at present")
#endif

#if defined(SIXIT_COMPILER_MSVC)
#  define SIXIT_FORCEINLINE    __forceinline
#elif defined (SIXIT_COMPILER_ANY_CLANG_OR_GCC)
#  define SIXIT_FORCEINLINE inline __attribute__((always_inline))
#else
#  define SIXIT_FORCEINLINE inline
#endif

#endif //sixit_core_core_h_included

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
