// Project: det-float, File: src/det_float/environment.hpp

// Copyright (C) 2023-2024 Six Impossible Things Before Breakfast Limited.
// This file is licensed under The 3-Clause BSD License, with full text available in the LICENSE file.
// Contributors: Bobula Dalma

#pragma once

#include <det_float/detail/asm_operations.hpp>

#include <cstdint>

namespace det_float {
namespace detail {
// Each read is volatile, because the compiler would otherwise reuse the result of an earlier call.
// Each mask has the bits that change a result. All of them are 0 in the default environment
#if defined(DET_FLOAT_X64_INTRINSICS) || defined(__x86_64__)
inline constexpr uint32_t mxcsr_denormals_are_zero = 1u << 6;
inline constexpr uint32_t mxcsr_rounding_mode = 0b11u << 13;
inline constexpr uint32_t mxcsr_flush_to_zero = 1u << 15;
inline constexpr uint32_t float_control_mask = mxcsr_denormals_are_zero | mxcsr_rounding_mode | mxcsr_flush_to_zero;

[[nodiscard]] inline uint32_t read_float_control() noexcept {
#	if defined(DET_FLOAT_X64_INTRINSICS)
	return _mm_getcsr();
#	else
	uint32_t mxcsr;
	asm volatile("stmxcsr %0" : "=m"(mxcsr));
	return mxcsr;
#	endif
}

#elif defined(__aarch64__)
inline constexpr uint64_t fpcr_flush_inputs_to_zero = 1u << 0; // Only with FEAT_AFP, otherwise it reads as 0
inline constexpr uint64_t fpcr_rounding_mode = 0b11u << 22;
inline constexpr uint64_t fpcr_flush_to_zero = 1u << 24;
// Without AH and DN on purpose: for the instructions of the library, they change only the bits of a NaN
inline constexpr uint64_t float_control_mask = fpcr_flush_inputs_to_zero | fpcr_rounding_mode | fpcr_flush_to_zero;

[[nodiscard]] inline uint64_t read_float_control() noexcept {
	uint64_t fpcr;
	asm volatile("mrs %0, fpcr" : "=r"(fpcr));
	return fpcr;
}

#else // RISC-V64, because asm_operations.hpp rejects every other platform. It has no flush mode
inline constexpr uint64_t float_control_mask = 0b111; // The whole rounding mode

[[nodiscard]] inline uint64_t read_float_control() noexcept {
	uint64_t frm;
	asm volatile("frrm %0" : "=r"(frm));
	return frm;
}
#endif
} // namespace detail

/// True when the calling thread rounds to nearest, with ties to even, and keeps subnormal inputs and results.
/// Each thread has its own float environment
[[nodiscard]] inline bool is_default_float_environment() noexcept {
	return (detail::read_float_control() & detail::float_control_mask) == 0;
}
} // namespace det_float
