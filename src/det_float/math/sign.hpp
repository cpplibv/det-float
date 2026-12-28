// Project: det-float, File: src/det_float/math/sign.hpp

// Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
// This file is licensed under The 3-Clause BSD License, with full text available in the LICENSE file.
// Contributors: Sherry Ignatchenko, Serhii Iliukhin, Bobula Dalma
#pragma once

namespace det_float {

template <typename fp>
[[nodiscard]] constexpr int sign(fp val) noexcept {
	return (val > fp(0.f)) - (val < fp(0.f));
}
} // namespace det_float
