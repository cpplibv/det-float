include(${PROJECT_SOURCE_DIR}/cmake/CPM.cmake)

# The short form implies EXCLUDE_FROM_ALL, which also keeps Doctest out of the install
CPMAddPackage("gh:doctest/doctest@2.5.3")
include(${doctest_SOURCE_DIR}/scripts/cmake/doctest.cmake)

find_package(Threads REQUIRED)

# Adds a Doctest executable with the main function of main.cpp. CTest lists each test case as <target>.<test case>
function(add_dmath_test target)
    add_executable(${target} main.cpp ${ARGN})
    target_link_libraries(${target} PRIVATE sixit::dmath doctest::doctest Threads::Threads)
    target_compile_options(${target} PRIVATE
        $<IF:$<CXX_COMPILER_FRONTEND_VARIANT:MSVC>,/W4,-Wall;-Wextra;-Wpedantic>
    )
    doctest_discover_tests(${target} TEST_PREFIX ${target}.)
endfunction()

add_dmath_test(sixit_dmath_unit_test
    test_accuracy.cpp
    test_fp_traits.cpp
    test_ieee_float_inline_asm.cpp
    test_mathf_exact.cpp
    test_mathf_exponential.cpp
    test_mathf_rounding.cpp
    test_mathf_trigonometric.cpp
    test_numbers.cpp
)
