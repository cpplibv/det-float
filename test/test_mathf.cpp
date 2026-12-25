#include "sixit/dmath/gamefloat/ieee_float_inline_asm.h"
#include "sixit/dmath/mathf/mathf.h"

#include <doctest/doctest.h>

namespace
{
    using fp = sixit::dmath::ieee_float_inline_asm;
    namespace mathf = sixit::dmath::mathf;
}

TEST_CASE("floor rounds toward negative infinity")
{
    CHECK(mathf::floor(fp(1.5f)).to_float() == 1.f);
    CHECK(mathf::floor(fp(-1.5f)).to_float() == -2.f);
    CHECK(mathf::floor(fp(-0.25f)).to_float() == -1.f);
    CHECK(mathf::floor(fp(3.f)).to_float() == 3.f);
}
