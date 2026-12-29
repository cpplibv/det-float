# To do: Det Float

This file lists open work only. `README.md` documents the accepted limitations.

## Performance

- [ ] **Investigate faster `min` and `max`.** They have the worst throughput ratio in the benchmark of `README.md`. The output bits must stay the same.

| Throughput, ns | `std` | Det Float | Ratio |
|---|---|---|---|
| `min`, GCC | 0.083 | 1.2 to 1.5 | 15 to 18 |
| `max`, GCC | 0.083 | 1.2 to 1.4 | 14 to 17 |
| `min`, Clang | 0.04 | 1.8 | 44 to 49 |
| `max`, Clang | 0.04 | 1.6 | 39 to 40 |

  - The latency is about the same as that of `std`.
  - `std` does less work. Det Float returns the other argument for a NaN, and it orders -0 before 0. The code has up to 4 conditions, and the last one is a comparison in asm, which the compiler cannot vectorize.
  - Idea 1: compare integers instead of floats. After `key = bits ^ ((bits >> 31) & 0x7fff'ffff)` with a signed shift, the order of the signed keys is the order of the floats, and -0 comes before 0. The compiler may then vectorize the loop.
    - Check that `to_bits` does not prevent this. With Clang and fast math, it hides the bits with an asm.
  - Idea 2: the CPU instructions, such as `minss` with a correction for NaN and zeros on x64. They differ between the platforms, and a loop stays scalar.
  - Measure throughput and latency with GCC and Clang, also with `-O3 -march=native -ffast-math`.
- [ ] **Faster `exp`**, with the calculation of musl in `intermediate_type` instead of integers. This changes output bits. A prototype gives the same bits with GCC and Clang, with and without fast math.

| | Integers (today) | `intermediate_type` |
|---|---|---|
| Largest error | 0.506 ulp | 0.502 ulp |
| Call in a loop, GCC | 1.9 ns | 1.4 ns |
| Call in a loop, Clang | 2.5 ns | 1.6 ns |
| Chain of calls, GCC | 6.3 ns | 8.0 ns |

  The integer code is slow with Clang and BMI2: with `-O3 -march=native`, a call in a loop takes 4.2 ns instead of 2.2 ns without BMI2.

## Accuracy

- [ ] **More accurate `log` near 1.** The largest error is 35.8 ulp, for example at `0x3f7826e0`. The absolute error stays below 2.3e-7. This changes output bits.
  - The calculation of musl in `intermediate_type` should avoid the error. There is no prototype yet.

## Verification

- [ ] **Check the code that MSVC generates with `/fp:fast` and `/arch:AVX2`.** The tests pass with these flags, but they find only the cases that they contain. The intrinsics are weaker than inline asm, because the compiler can still change them.
  - `ieee_multiply_float` and `ieee_divide_float` use `_mm_movelh_ps` to stop the compiler from fusing a product and a sum.
- [ ] **Test a `_df` literal below the range of `double` with MSVC**, such as `1e-400_df`. It must not compile, but it may give 0 without an error.
- [ ] **Run the benchmark with MSVC.**
- [ ] **Test `is_default_float_environment` with `FIZ`**, the separate flush mode for inputs of new ARM64 CPUs. The tests cover the other flush modes.

## Features

- [ ] **A build flag that makes the bits of a NaN deterministic**, such as `DET_FLOAT_DETERMINISTIC_NAN`, off by default. With it, every operation with a NaN result returns `0x7fc00000`.
  - Cost at run time, in a prototype on x64: a polynomial takes 1.2 ns instead of 0.4 ns, and a sum in a loop is as fast as before. ARM64 and RISC-V64 are not measured.
  - Work in the library: the arithmetic operators and `sqrt` on each platform, and a check of every function that returns a NaN argument or builds a NaN. RISC-V64 needs little, because its arithmetic already returns this NaN.
  - Work in the tests: the determinism test must compare the bits of a NaN when the flag is on, and CI needs a variant with the flag.
  - Every translation unit of a program must use the same value of the flag. Otherwise, the linker silently mixes two versions of the same function.
- [ ] **Accept mixed arguments in the math functions with two arguments**: `max(x, 1.f)`, `fmod(x, 2)`, `atan2(y, 1.f)`. Today, both arguments must have the type `fp`.
- [ ] **Add on demand:** `sincos`, `pow`, `hypot` and `std::hash`. They have no user yet.
- [ ] **MSVC on ARM64.** The library rejects it, because it has no NEON intrinsics. Leave it out until somebody needs it.

## Other float classes

- [ ] **Decide which classes of upstream come back, and when.** The best candidate is `ieee_float_soft`: it needs no asm, no compiler flags and no default float environment.
  - Each class needs the same tests as `ieee_float_inline_asm`.
  - `git show 2666d43:<path>` shows the removed code. `2666d43` is the last commit with all classes, in `sixit/dmath/gamefloat/`.

| Upstream class | How it works | Before it can come back |
|---|---|---|
| `ieee_float_soft` | Integer math, from Berkeley SoftFloat | Make it `constexpr`, add the SoftFloat license to `THIRD-PARTY-NOTICES` |
| `ieee_float_static_lib` | Operations in a separate `.cpp` file | Deterministic only without LTO, and the library is header-only now |
| `ieee_float_if_strict_fp` | Plain `float` operations | Deterministic only with strict compiler flags |
| `ieee_float_if_semicolon_prohibits_reordering` | Plain `float`, one operation per statement | Deterministic only with strict compiler flags |
| `float_with_sixit` | Plain `float` | Not deterministic, useful only as a reference in tests and benchmarks |

  Upstream also had the type `fixed_point`, in `sixit/dmath/fixedpoint/`. Its README called the type unfinished.
