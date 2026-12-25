/*
Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
This file is licensed under The 3-Clause BSD License, with full text available at the end of the file.
Contributors: Sherry Ignatchenko, Guy Davidson, Dmytro Ivanchykhin, Victor Istomin, Marcos Bracco, Vladyslav Merais, Bobula Dalma
*/

#ifndef sixit_core_guidelines_h_included
#define sixit_core_guidelines_h_included

#include <assert.h>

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
