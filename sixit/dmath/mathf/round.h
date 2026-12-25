/*
Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
This file is licensed under The 3-Clause BSD License, with full text available at the end of the file.
Contributors: Sherry Ignatchenko, Serhii Iliukhin, Bobula Dalma
*/
#ifndef sixit_dmath_math_operations_round_h_included
#define sixit_dmath_math_operations_round_h_included

#include "__utils.h"

namespace sixit::dmath::mathf
{
    template <typename fp>
    inline fp _round(fp val)
    {
#ifndef SIXIT_DMATH_USE_SIXIT_FOR_NON_DETERMINISTIC        
        if constexpr (std::is_same_v<float, fp>)
        {
            return std::round(val);
        } else {
#endif // SIXIT_DMATH_USE_SIXIT_FOR_NON_DETERMINISTIC                  

            using traits = sixit::dmath::fp_traits<fp>;

            // From 2^23 on, floats have no fraction bits. NaN and infinity also return here
            if (traits::get_exp(val) >= 23)
                return val;

            // The constants take the sign of val on purpose: a branch on the sign is slow when signs are random
            const uint32_t sign = traits::bit_cast_to_ieee_uint32(val) & 0x8000'0000;
            const auto with_sign = [sign](uint32_t bits) { return traits::bit_cast_from_ieee_uint32(bits | sign); };

            // Adding 2^23 pushes the fraction bits out, which rounds to the nearest integer, ties to even
            const fp shift = with_sign(0x4b00'0000); // 2^23
            fp y = val + shift - shift;
            // A tie went toward zero: y - val is exactly 0.5 with the opposite sign
            if (traits::bit_cast_to_ieee_uint32(y - val) == (0xbf00'0000 ^ sign))
                y = y + with_sign(0x3f80'0000); // 1

            // Keeps -0 for inputs such as -0.3
            return with_sign(traits::bit_cast_to_ieee_uint32(y));
#ifndef SIXIT_DMATH_USE_SIXIT_FOR_NON_DETERMINISTIC            
        }
#endif // SIXIT_DMATH_USE_SIXIT_FOR_NON_DETERMINISTIC               
    }

    template <typename fp>
    inline auto round(fp val)
    {
        return _round(sixit::dmath::fp_traits<fp>::to_fallback(val));
    }

    template <typename fp, sixit::units::physical_dimension dim_>
    inline sixit::units::dimensional_scalar<fp, dim_> round(sixit::units::dimensional_scalar<fp, dim_> val)
    {
        return sixit::units::dimensional_scalar<fp, dim_>({ round<fp>(val.value), sixit::units::internal_constructor_of_dimensional_scalar_from_fp() });
    }
} //  sixit::dmath::mathf

#endif // sixit_dmath_math_operations_round_h_included
/*
The 3-Clause BSD License

Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.

Contributors: Sherry Ignatchenko, Serhii Iliukhin, Bobula Dalma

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