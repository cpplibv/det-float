# Det Float

Det Float is a header-only C++26 library for deterministic floating-point math. `README.md` describes the API, the build options, the tests and the known limitations. `todo.md` lists the open work.

## Goal

The float class SHOULD behave like `float`, but deterministic. Code SHOULD switch from `float` to the float class with a rename of the type:
- Support what `float` supports, with the same meaning. This includes the implicit conversions, the operators and the compiler warnings.
- Determinism wins over this goal. Where the two conflict, prefer a compile error to a result that can silently depend on the platform.
- `README.md` lists every difference from `float`.

## Determinism

Each operator, conversion and math function MUST give the same output bits for the same input bits:
- for every input, which includes subnormals, infinities and NaN. The sign and the payload of a NaN result are the exception
- on every supported CPU, compiler and set of compiler flags, in the default float environment
- at run time and in constant expressions

The supported platforms are GCC and Clang on x64, ARM64 and RISC-V64, and MSVC and clang-cl on x64.

## Layout

| Path | Content |
|:---|:---|
| `src/det_float/ieee_float_inline_asm.hpp` | The float class |
| `src/det_float/traits.hpp` | `fp_traits`, the interface of a float class for the math functions |
| `src/det_float/math/` | One header for each math function, or for a closely related group |
| `src/det_float/detail/` | The asm operations and intrinsics of each platform |
| `test/` | Unit tests, determinism tests and brute force tests |
| `benchmark/` | The benchmark against `float` and `std` |

- Add a new header to `CMakeLists.txt`. Add a header in `math/` to `math.hpp` too.
- Math functions are templates on the float class `fp`, because other float classes may come back. They MUST NOT include `ieee_float_inline_asm.hpp` or depend on it.
- Internals are in the namespace `det_float::detail`.

## Code

- Write portable C++26. Keep GNU extensions inside the GCC and Clang branches. Do not use `__int128`, and do not rely on a `long double` that is wider than `double`: MSVC has neither.
- Do calculations in `fp` or in `fp_traits<fp>::intermediate_type`. A plain `float` or `double` operation at run time depends on the compiler flags.
- Use `constexpr`, `noexcept` and `[[nodiscard]]` where possible.
- Put the fields of a class first.
- Omit the braces of a single statement. `.clang-format` has the other format rules.
- Start each source file with `// Project: det-float, File: <path>`.
- Keep the copyright lines, the contributors and the third-party notices of each file. A merged file keeps those of all its sources.

## Tests

Build and run the tests. The configure step downloads Doctest:
```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure --parallel 8
```

- Test with GCC and with Clang. Select the compiler with `-DCMAKE_CXX_COMPILER=clang++`.
- When a change can affect output bits, run the brute force tests with both compilers. Add `-DDET_FLOAT_BRUTE_FORCE_TESTS=ON`, and select them with `ctest -L brute_force`.
- A bug fix needs a test that fails without the fix.
- Update a pinned checksum in `test/test_determinism.cpp` only for an intended change of the output bits. Otherwise, a different checksum is a bug.
- Remove a `should_fail` mark together with the bug that it marks.
- The GitHub workflow covers the other platforms. Name every platform that you did not test.
- For a change of performance, run the benchmark before and after it with both compilers. `README.md` describes the benchmark.

## Documentation and commits

- Update `README.md` when the API, an error bound or a limitation changes.
- When an item of `todo.md` is done, delete it. Do not check it off.
- A commit message is one subject line without a body: `<area>: <Imperative sentence>`. The area is a folder or a topic, such as `math`, `detail`, `test`, `cmake`, `ci` or `docs`. Use `all` for several areas.
- Put a change that only formats code in its own commit.
