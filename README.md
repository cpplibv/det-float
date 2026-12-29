# Det Float
Det Float is a cross-platform deterministic math lib (as ~~seen on TV~~ presented on CppCon24)

The library has a new name: Det Float, or `det-float` as an identifier. The old name was `sixit-dmath`. The namespace is now `det_float`, the include path is `<det_float/...>`, and the CMake target is `det-float::det-float`.

**This repository is a cut-down version of the library, originally forked from [sixitbb/sixit-dmath](https://github.com/sixitbb/sixit-dmath).** Six Impossible Things Before Breakfast Limited published the original. The fork starts at version 0.0.1, commit [`ad5d60c`](https://github.com/sixitbb/sixit-dmath/commit/ad5d60cd0c578cde3b5c67b2a61edcb27021da2f).

**[Slides from Sherry's talk on CppCon24 on Sep 20](https://github.com/sixitbb/.github/blob/main/profile/FP%20Determinism.pdf)**

## The Big Idea
The idea is to provide a library which (to the best of our knowledge) allows for fully<sup>(1)</sup> deterministic floating-point calculations across all our supported platforms (currently: 3 CPU architectures, 3 compilers, and 6 OS's). TBD: add link to CppCon presentation as soon as it is out. 

This fork contains one float class and the math functions for it. The math functions are a templatized version of the well-known [MUSL library](https://www.musl-libc.org), except `exp`, which computes in integers. They do not accept `float`.

`det_float::ieee_float_inline_asm` DOES NOT rely on compiler flags (as far as we know), except for the cases in [Known Limitations](#known-limitations). Average Performance is roughly 0.75-0.90 of that of float.
   - As MSVC doesn't support inline asm, we're using intrinsics there instead; however, intrinsic-based implementation looks a bit more shaky (we had to resort to some trickery to prevent compiler from optimizing intrinsics and breaking determinism). 

The float class should behave like `float`, so that a rename of the type is enough to switch. With `using fp = det_float::ieee_float_inline_asm;`:
   - Every type that converts to `float` implicitly also converts to `fp`: `fp x = 1;`, `x * 2`, `0.5 * x`, `x < count`. The result is the nearest `float`, with ties to even.
   - The compiler gives the same warnings for these conversions as for `float`, at the same place. With `-Wconversion`, `fp x = count;` warns for an `int`, but `fp x = 1;` and the explicit `fp(count)` do not.
   - `if (x)`, `!x`, `++x` and `x--` work as for `float`.

The differences from `float`:
   - A conversion from `fp` to another type must be explicit, such as `static_cast<float>(x)` or `int(x)`. An implicit one would let `std::sin(x)` compile, and silently calculate in `float`. It would also make `condition ? x : 0.f` ambiguous.
   - An operation with a `double` gives an `fp`, and rounds the `double` to `float` first: `x * 0.1` is `x * 0.1f`. With `float`, it calculates in `double`. This also applies to comparisons: `fp(0.1f) == 0.1` is true.
   - `fp x = {1};` does not compile. Write `fp x = 1;` or `fp x{1};`.

`_df` is the literal of the float class, in `det_float/literals.hpp`. Every platform gives the same bits:
```cpp
#include <det_float/literals.hpp>

using namespace det_float::literals;

constexpr auto step = 0.1_df;
constexpr auto half_turn = 180_df;
```
   - A literal with a point or an exponent gives the nearest `float` of the written number, also for hexadecimal numbers such as `0x1.8p-3_df`.
   - A literal too close to the middle of two floats does not compile, because its result could depend on the platform. This is rare. Use the suffix `f` there: `fp(7.038531e-26f)` instead of `7.038531e-26_df`.
   - An integer literal must be exact: `16'777'217_df` does not compile.
   - A literal that rounds to infinity does not compile, and neither does one that is not 0 but rounds to 0, such as `1e-50_df`.

`static_cast` converts the float class to an integer. The conversion truncates toward zero, and every input gives the same result on every platform:
   - A value that does not fit gives the nearest limit of the integer type.
   - NaN gives 0.

`from_ratio` gives the nearest `float` to a quotient of two integers, with one rounding. `fp(a) / fp(b)` rounds up to three times:
```cpp
#include <det_float/math/ratio.hpp>

fp seconds = det_float::from_ratio<fp>(ticks, ticks_per_second);
```

`to_ratio`, in the same header, is the reverse of `from_ratio`. It gives an `int64_t` numerator and a `uint64_t` denominator in lowest terms: `to_ratio(fp(-2.5f))` gives `{-5, 2}`. It is exact from 2^-40 on, and a smaller value rounds to a multiple of 2^-63. The value must be below 2^63 and not below -2^63. An integer gives itself over 1: `to_ratio(5)` gives `{5, 1}`.

`decompose`, in `det_float/math/decompose.hpp`, gives the exact integers of a finite value: `value == mantissa * 2^exponent`. For example, `decompose(fp(1.5f))` gives `{0xc0'0000, -23}`.

`copysign`, in `det_float/math/copysign.hpp`, is exact for every input, and a NaN keeps its payload.

The constants of `std::numbers` work with the float class, such as `std::numbers::pi_v<fp>`. Each one is the nearest `float`. `det_float/ieee_float_inline_asm.hpp` provides them.

`std::format` accepts the float class with every format specification of `float`, for `char` and `wchar_t`. The header is separate, because `<format>` is slow to compile:
```cpp
#include <det_float/format.hpp>

std::format("{}", fp(0.1f)); // "0.1", the shortest text that reads back as the same float
std::format("{:+10.3f}", fp(1.5f)); // "    +1.500"
```
The text is the same as for a `float` without fast math. It does not depend on the compiler flags, or on the float environment of the thread. The standard leaves the digits of `{:a}` open, so they can depend on the standard library.

The float class and the math functions also work in constant expressions. The compiler computes the output bits of a build without fast math and FMA. A division by zero and an operation with a NaN result do not compile there. GCC also rejects an overflow to infinity.

`sin`, `cos` and `tan` are accurate for every finite argument: the largest error is 0.501 ulp for `sin` and `cos`, and 0.502 ulp for `tan`. They compute in a deterministic `double`, which uses inline asm or intrinsics like the float class. The largest error of `exp` is 0.506 ulp.

The other float classes, the soft float, the fixed point type, the units and the `strtod` code of [upstream](https://github.com/sixitbb/sixit-dmath) are not part of this fork.

<sup>(1)</sup> - except the bits of a NaN and the other cases in [Known Limitations](#known-limitations)

## WARNING: strict proofs are plain IMPOSSIBLE in this field
While ALL our implementations pass ALL our tests (if applicable, under restrictions listed above), it is next to impossible to provide any strict guarantees. 
- ❗**IF YOU RUN INTO A DISCREPANCY AND CAN PROVIDE A REPRO - PLEASE PLEASE PLEASE DO IT** :pray: :pray: :pray:❗

## WARNING: APIs are SUBJECT TO CHANGE WITHOUT NOTICE
We are currently at version 0.0.1, and we will NOT commit to APIs being stable at least until v0.1.0... 

## Supported Platforms
In our speak, "platform" = "CPU+Compiler+OS". `ieee_float_inline_asm` supports x64 with Clang, GCC and MSVC, and ARM64 and RISC-V64 with Clang and GCC. RISC-V64 needs the D extension.

## Known Limitations
### Determinism
- **The sign and the payload of a NaN result depend on the CPU and on the function.** For example, infinity - infinity gives `0xffc00000` on x64 and `0x7fc00000` on ARM64 and RISC-V64.
  - Whether a result is a NaN is the same everywhere. Only `to_bits`, `to_float`, `signbit`, `copysign` and the text of a NaN can differ.
  - `std::format` writes `-nan` for a NaN with a sign bit, as it does for `float`. The text of the same NaN result can therefore be `nan` on one CPU and `-nan` on another.
  - `copysign(x, nan)` gives a number that takes its sign from the NaN, so this result can also differ.
  - Before you hash or send bits, replace every NaN with one fixed value: `isnan(x) ? 0x7fc0'0000 : x.to_bits()`.
  - This will not be fixed. A fixed NaN in every operator costs too much: in a prototype on x64, a polynomial took 1.2 ns instead of 0.4 ns. An optional build flag for it is a possible improvement.
- **The CPU must be in the default float environment**: it rounds to nearest, and it keeps subnormals. The library does not check this on its own. Call `is_default_float_environment` to check it.
  - With GCC and Clang, linking a program with `-ffast-math` makes the CPU flush subnormals to zero. `0x1p-126 * 0.5` then gives 0 instead of `0x1p-127`.
  - Call `std::fesetenv(FE_DFL_ENV)` at the start of the program to undo this. Another library can also change the environment.
  - Each thread has its own environment, and a new thread can inherit it. Check it in every thread that uses the library:
    ```cpp
    #include <det_float/environment.hpp>

    #include <cfenv>

    void simulation_thread() {
        std::fesetenv(FE_DFL_ENV);
        // ... code that can change the environment, such as the start of another library
        if (!det_float::is_default_float_environment())
            report_error("The float environment of this thread changed");
    }
    ```
- **GCC with `-ffast-math` can lose the sign of a `constexpr` -0.** The cause is `-fno-signed-zeros`, a part of `-ffast-math`. Add `-fsigned-zeros` after `-ffast-math` to prevent it.
  - This flag lets GCC treat 0 and -0 as the same constant. The class prevents this at run time, but not for a `constexpr` variable of the class.
  - On every CPU, a function that selects between a `constexpr` 0 and a `constexpr` -0 can return the wrong one. GCC can also merge two functions that differ only in such a zero. On ARM64, each use of a `constexpr` -0 can give 0.
  - A -0 that the code makes at run time keeps its sign, for example `fp zero = -0.f` without `constexpr`.
- **With MSVC, the library uses intrinsics, which the compiler can change.** MSVC has no inline asm on x64. The code has workarounds against `/fp:fast` and `/fp:contract`, but these are weaker than inline asm.

### Constant expressions
- **An operation with a NaN result and a division by zero do not compile there.** Examples are `sqrt(-1)`, `sin(infinity)` and `log10(0)`. With GCC, an overflow to infinity does not compile either.
- **With MSVC, a constant expression that needs the `float` of a signaling NaN does not compile.** Examples are `to_float()`, `+` and `<` with the signaling NaN `0x7fa00000`. The error names `msvc_cannot_hold_a_signaling_nan_during_consteval`.
  - Cause: MSVC makes the signaling NaN quiet there, which changes its bits. The compile error prevents a different result than at run time.
  - `from_bits`, `to_bits`, the unary minus and `isnan` accept a signaling NaN in constant expressions. At run time, there is no limit.
  - The library cannot detect a `float` that MSVC has already changed. For example, a `constexpr` conversion of `std::numeric_limits<float>::signaling_NaN()` gives a quiet NaN. Use `std::numeric_limits<det_float::ieee_float_inline_asm>::signaling_NaN()`.

### Accuracy
Every platform gives the same bits, but these are not always the nearest `float`. The largest errors, in ulp:

| `sqrt`, `fmod` | `sin`, `cos` | `tan` | `exp` | `log10` | `atan` | `acos` | `atan2` | `asin` | `log` |
|:---:|:---:|:---:|:---:|:---:|:---:|:---:|:---:|:---:|:---:|
| nearest | 0.501 | 0.502 | 0.506 | 0.84 | 0.86 | 0.93 | 1.51 | 2.5 | 35.8 |

- The large error of `log` occurs only near 1, where the result is close to 0. The absolute error there stays below 2.3e-7.
- The value for `atan2` comes from a sample of 2^28 pairs.

### Usage
- **Integers and `double` convert to the class implicitly, and can lose precision**, as for `float`. The result is still deterministic.
  - An integer above 2^24 (16777216) can change: `fp x = 16777217` gives 16777216. Smaller integers are exact.
  - A `double` changes unless a `float` can hold it: `0.5` is exact, `0.1` is rounded, and `1e300` gives infinity.
  - Compile with `-Wconversion` to get a warning, or with `-Werror=conversion` to get an error. `-Wall -Wextra` does not include it.
- **There is no support for other platforms**: MSVC on ARM64, x86-32, RISC-V32 and WASM. The compiler reports an error there, and also with `-fsingle-precision-constant` of GCC.

## Dependencies, Install and Building
Dependencies and Install:
- None. This fork contains the parts of [sixit/core](https://github.com/sixitbb/sixit-core/tree/8cdeee51be6258aadf776189af0a487572fcbb10) that Det Float uses: `asm_operations.hpp` and `guidelines.hpp`, under `src/det_float/detail`.

Differences from sixit/core `8cdeee5`:
- `asm_operations.hpp` contains the platform detection of `core.h`. It has no code for WASM, x86-32 and RISC-V32, and an unsupported platform is an error.
- `guidelines.hpp` contains only `DET_FLOAT_ASSUMERT`, with its fallback from `lwa.h`.

Building:
Det Float is a HEADER-ONLY LIB, no build is really necessary. It needs C++26. The CMake support needs CMake 3.25 or later, and every method below gives the same target, `det-float::det-float`.

CMake must also know the C++26 mode of your compiler. When the configure step does not know `cxx_std_26` for a new compiler, use a newer CMake. MSVC needs CMake 4.5.2 or later.

### CPM
Add [CPM](https://github.com/cpm-cmake/CPM.cmake) to your project, then add the library. There are no release tags yet, so replace `<commit>` with the full hash of a commit:
```cmake
include(cmake/CPM.cmake)

CPMAddPackage(
    NAME det-float
    GITHUB_REPOSITORY cpplibv/det-float
    GIT_TAG <commit>
)

target_link_libraries(my_app PRIVATE det-float::det-float)
```

### find_package
Install the library:
```sh
cmake -S . -B build -DDET_FLOAT_BUILD_TESTS=OFF
cmake --install build --prefix <prefix>
```
Then add `<prefix>` to `CMAKE_PREFIX_PATH` and use the package:
```cmake
find_package(det-float 0.0.1 REQUIRED)

target_link_libraries(my_app PRIVATE det-float::det-float)
```
The version must match exactly, because the API is not stable yet. The install includes `LICENSE` and `THIRD-PARTY-NOTICES`, under `share/licenses/det-float`.

### Options
| Option | Default | Effect |
|:---|:---|:---|
| `DET_FLOAT_INSTALL` | `ON` only when Det Float is the top level project | Adds the install rules |
| `DET_FLOAT_BUILD_TESTS` | `ON` only when Det Float is the top level project | Builds the tests |
| `DET_FLOAT_BRUTE_FORCE_TESTS` | `OFF` | Adds the brute force determinism tests |
| `DET_FLOAT_BUILD_BENCHMARKS` | `ON` only when Det Float is the top level project | Builds the [benchmark](#benchmark) |
| `DET_FLOAT_TEST_ARCH` | `native` | The `-march` value of the native and fast math tests, with GCC and Clang |

Set `DET_FLOAT_INSTALL` to `ON` when your project installs and exports a target that links to `det-float::det-float`.

### Tests
The tests use [Doctest](https://github.com/doctest/doctest). The configure step downloads CPM and Doctest from GitHub. The library itself does not need them. Build and run the tests:
```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```
Set `CPM_SOURCE_CACHE` to a directory to keep the downloads for the next build directory.

The unit tests compile in 2 variants: with the flags of the build type, and with `-O3 -march=native -ffast-math`. The determinism test compiles in 4 variants: without optimization, with `-O2`, with `-O3 -march=native`, and with `-O3 -march=native -ffast-math`. Every variant must give the same pinned checksums. The tests of `std::format` compile with the same 4 sets of flags. The normal test run uses a small sample of inputs. For the first 8192 of them, the compiler also calculates the results in constant expressions, and the test compares both results. Inputs that do not compile there are left out, such as those with a NaN result.

The brute force tests use all 2^32 inputs of each unary function, and 2^28 pairs for each binary function. They run in the 3 optimized variants, and take about 1 minute on 32 CPU threads. Add them with an option, then select them with their label:
```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DDET_FLOAT_BRUTE_FORCE_TESTS=ON
cmake --build build --config Release
ctest --test-dir build -C Release -L brute_force --output-on-failure
```
Use `-LE brute_force` to run only the other tests.

On Debian and Ubuntu, a toolchain file builds the tests for RISC-V64 and runs them with QEMU. It needs the packages `g++-riscv64-linux-gnu` and `qemu-user`:
```sh
cmake -S . -B build-riscv64 -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=cmake/riscv64-linux-gnu.cmake
```

When a checksum differs, the test prints the new checksums. The brute force tests also print the range of the inputs with a different output. Update a pinned checksum in `test/test_determinism.cpp` only for an intended change of the output bits. A `should_fail` mark in the same file shows a known limitation.

### Benchmark
The benchmark compares `float` and the functions of `std` with Det Float. It is not a test, because timings on a shared machine are noisy. Build it in Release and run it on an idle machine:
```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DDET_FLOAT_BUILD_BENCHMARKS=ON
cmake --build build --config Release --target det_float_benchmark
./build/benchmark/det_float_benchmark
```
A multi config generator, such as Visual Studio, puts the program into `build/benchmark/Release`.

Each row is one operation with random inputs from the range. The times are in nanoseconds per operation, from the fastest of many rounds:
- **Throughput**: operations on independent inputs, in a loop over arrays.
- **Latency**: a chain in which each input depends on the previous result. The time includes the multiplication and the addition that make this dependency. The row `(empty)` shows the chain without an operation.
- **Ratio**: the time of Det Float divided by the time of `float`. Above 1, Det Float is slower.
- **geomean**: the geometric means. They leave out the `(empty)` row and the extra ranges of `sin`, `cos` and `tan`.

How to read the results:
- The compiler can vectorize the plain `float` loops, but not the inline asm. Operators such as `+` and `*` therefore differ more in throughput than in latency.
- `std::min` and `std::max` do less work than the functions of Det Float, which define the result for NaN and -0.
- With fast math, the compiler can reorder the `float` chain, and the latency ratios are then not comparable.
- The speed of the functions of `std` depends on the math library of the platform.
- The ratios therefore apply only to the machine that ran them.

## Testing Data of Upstream
### Correctness

|| float, max flags | float, no-fast-math flags | float, strict-fp flags | All ieee_float_* classes of upstream, sum across 3 different sets of optimization flags |
|:---|:---:|:---:|:---:|:---:| 
| GCC/x64 | 17/163 | 16/163 | 14/163 | 0/489 |
| MSVC/x64 | 17/163 | 17/163 | 14/163 | 0/489 |
| Apple Clang/ARM64 | 23/163 | 23/163 | 14/163 | 0/489 |
| GCC/RISC-V | 25/163 | 24/163 | 14/163 | 0/489 |

*Legend: Number of failed tests / number of total tests*

### Performance 
|| ieee_float _inline_asm |
|:---|:---:|
| GCC/x64 | 1.19x |
| MSVC/x64 | 1.33x |
| Apple-Clang/ARM64 | 1.32x |
| GCC/RISC-V | 1.10x |

*Legend: Execution times, normalized to built-in float on respective platform, geometric mean over tests*

## License
The [BSD 3-Clause License](LICENSE) of upstream applies to this fork. The math functions are ported from musl, and the argument reduction of `sin`, `cos` and `tan` for large arguments follows the Arm Optimized Routines. Both have the [MIT license](THIRD-PARTY-NOTICES). Keep `LICENSE`, `THIRD-PARTY-NOTICES` and the copyright notices in the source files when you redistribute the code. Some files in `src/det_float/math` also carry the notices of Sun Microsystems and Arm Limited.
