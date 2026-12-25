# Det Float
Det Float is a cross-platform deterministic math lib (as ~~seen on TV~~ presented on CppCon24)

The library has a new name: Det Float, or `det-float` as an identifier. The namespaces, the folders, the CMake names and the repository still have the old name, `sixit-dmath` or `sixit::dmath`. They will change later.

**This repository is a cut-down version of the library, originally forked from [sixitbb/sixit-dmath](https://github.com/sixitbb/sixit-dmath).** Six Impossible Things Before Breakfast Limited published the original. The fork starts at version 0.0.1, commit [`ad5d60c`](https://github.com/sixitbb/sixit-dmath/commit/ad5d60cd0c578cde3b5c67b2a61edcb27021da2f). Bobula Dalma and Császár Mátyás now develop it independently and keep only the parts that they need. This fork is not affiliated with or endorsed by the original authors.

**[Slides from Sherry's talk on CppCon24 on Sep 20](https://github.com/sixitbb/.github/blob/main/profile/FP%20Determinism.pdf)**

## The Big Idea
The idea is to provide a library which (to the best of our knowledge) allows for fully<sup>(1)</sup> deterministic floating-point calculations across all our supported platforms (currently: 4 CPU architectures, 3 compilers, and 6 OS's). TBD: add link to CppCon presentation as soon as it is out. 

This fork contains one float class and the math functions for it. The math functions are a templatized version of the well-known [MUSL library](https://www.musl-libc.org). They do not accept `float`.

`sixit::dmath::ieee_float_inline_asm` DOES NOT rely on compiler flags (as far as we know). Average Performance is roughly 0.75-0.90 of that of float.
   - As MSVC doesn't support inline asm, we're using intrinsics there instead; however, intrinsic-based implementation looks a bit more shaky (we had to resort to some trickery to prevent compiler from optimizing intrinsics and breaking determinism). 

`static_cast` converts the float class to an integer. The conversion truncates toward zero, and every input gives the same result on every platform:
   - A value that does not fit gives the nearest limit of the integer type.
   - NaN gives 0.

The float class and the math functions also work in constant expressions. The compiler computes the output bits of a build without fast math and FMA. These expressions do not compile:
   - A division by zero, or an operation with a NaN result. GCC also rejects an overflow to infinity.
   - `sin`, `cos` and `tan` of an argument from about 4.2e8 (`0x4dc90fdb`) on.

The other float classes, the soft float, the fixed point type, the units and the `strtod` code of [upstream](https://github.com/sixitbb/sixit-dmath) are not part of this fork.

<sup>(1)</sup> - except maybe when dealing with NaNs

## WARNING: strict proofs are plain IMPOSSIBLE in this field
While ALL our implementations pass ALL our tests (if applicable, under restrictions listed above), it is next to impossible to provide any strict guarantees. 
- ❗**IF YOU RUN INTO A DISCREPANCY AND CAN PROVIDE A REPRO - PLEASE PLEASE PLEASE DO IT** :pray: :pray: :pray:❗

## WARNING: APIs are SUBJECT TO CHANGE WITHOUT NOTICE
We are currently at version 0.0.1, and we will NOT commit to APIs being stable at least until v0.1.0... 

## Supported Platforms
In our speak, "platform" = "CPU+Compiler+OS". `ieee_float_inline_asm` supports x64 with Clang, GCC and MSVC, and ARM64 and RISC-V64 with Clang and GCC.

## Dependencies, Install and Building
Dependencies and Install:
- None. This fork contains the parts of [sixit/core](https://github.com/sixitbb/sixit-core/tree/8cdeee51be6258aadf776189af0a487572fcbb10) that Det Float uses, under `sixit/core`.
- Do not add a separate sixit/core to the include path. Two versions of the same headers would compete.

Differences from sixit/core `8cdeee5`:
- `core.h`, `lwa.h` and `guidelines.h` contain only what Det Float uses.
- `lwa.h` does not include `<format>`, `<print>` or the bundled {fmt}.
- `lwa.h` and `guidelines.h` include every standard header that they use.

Building:
Det Float is a HEADER-ONLY LIB, no build is really necessary. It needs C++26. The CMake support needs CMake 3.25 or later, and every method below gives the same target, `sixit::dmath`.

CMake must also know the C++26 mode of your compiler. When the configure step does not know `cxx_std_26` for a new compiler, use a newer CMake.

### CPM
Add [CPM](https://github.com/cpm-cmake/CPM.cmake) to your project, then add the library. There are no release tags yet, so replace `<commit>` with the full hash of a commit:
```cmake
include(cmake/CPM.cmake)

CPMAddPackage(
    NAME sixit-dmath
    GITHUB_REPOSITORY VaderDev/sixit-dmath
    GIT_TAG <commit>
)

target_link_libraries(my_app PRIVATE sixit::dmath)
```

### find_package
Install the library:
```sh
cmake -S . -B build -DSIXIT_DMATH_BUILD_TESTS=OFF
cmake --install build --prefix <prefix>
```
Then add `<prefix>` to `CMAKE_PREFIX_PATH` and use the package:
```cmake
find_package(sixit-dmath 0.0.1 REQUIRED)

target_link_libraries(my_app PRIVATE sixit::dmath)
```
The version must match exactly, because the API is not stable yet. The install includes `LICENSE` and `THIRD-PARTY-NOTICES`, under `share/licenses/sixit-dmath`.

### Options
| Option | Default | Effect |
|:---|:---|:---|
| `SIXIT_DMATH_INSTALL` | `ON` only when Det Float is the top level project | Adds the install rules |
| `SIXIT_DMATH_BUILD_TESTS` | `ON` only when Det Float is the top level project | Builds the tests |
| `SIXIT_DMATH_BRUTE_FORCE_TESTS` | `OFF` | Adds the brute force determinism tests |

Set `SIXIT_DMATH_INSTALL` to `ON` when your project installs and exports a target that links to `sixit::dmath`.

### Tests
The tests use [Doctest](https://github.com/doctest/doctest). The configure step downloads CPM and Doctest from GitHub. The library itself does not need them. Build and run the tests:
```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```
Set `CPM_SOURCE_CACHE` to a directory to keep the downloads for the next build directory.

The determinism test compiles in 4 variants: without optimization, with `-O2`, with `-O3 -march=native`, and with `-O3 -march=native -ffast-math`. Every variant must give the same pinned checksums. The normal test run uses a small sample of inputs.

The brute force tests use all 2^32 inputs of each unary function, and 2^28 pairs for each binary function. They run in the 3 optimized variants, and take about 1 minute on 32 CPU threads. Add them with an option, then select them with their label:
```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DSIXIT_DMATH_BRUTE_FORCE_TESTS=ON
cmake --build build --config Release
ctest --test-dir build -C Release -L brute_force --output-on-failure
```
Use `-LE brute_force` to run only the other tests.

When a checksum differs, the test prints the new checksums. The brute force tests also print the range of the inputs with a different output. Update a pinned checksum in `test/test_determinism.cpp` only for an intended change of the output bits. A few functions have known bugs in some variants. The `should_fail` marks in the same file list them.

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

## Contributors
Contributors to this fork:
- Bobula Dalma
- Császár Mátyás

The `Contributors:` line in the header of each file names the original authors and the fork contributors who changed that file.

## License
The [BSD 3-Clause License](LICENSE) of upstream applies to this fork. The math functions are ported from musl, which has the [MIT license](THIRD-PARTY-NOTICES). Keep `LICENSE`, `THIRD-PARTY-NOTICES` and the copyright notices in the source files when you redistribute the code. Some files in `sixit/dmath/mathf` also carry the notices of Sun Microsystems and Arm Limited.
