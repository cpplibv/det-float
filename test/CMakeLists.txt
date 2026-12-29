include(${PROJECT_SOURCE_DIR}/cmake/CPM.cmake)

# The short form implies EXCLUDE_FROM_ALL, which also keeps Doctest out of the install
CPMAddPackage("gh:doctest/doctest@2.5.3")
include(${doctest_SOURCE_DIR}/scripts/cmake/doctest.cmake)

find_package(Threads REQUIRED)

# Adds a Doctest executable with the main function of main.cpp. CTest lists each test case as <target>.<test case>
#   SOURCES          The files with the test cases
#   OPTIONS          Compile options, which win over the options of the build type
#   TEST_PROPERTIES  Properties of every test case in CTest
function(add_det_float_test target)
    cmake_parse_arguments(PARSE_ARGV 1 arg "" "" "SOURCES;OPTIONS;TEST_PROPERTIES")

    add_executable(${target} main.cpp ${arg_SOURCES})
    target_link_libraries(${target} PRIVATE det-float::det-float doctest::doctest Threads::Threads)
    # Without /utf-8, MSVC stores string literals in the code page of the build machine, which cannot hold every character
    target_compile_options(${target} PRIVATE
        $<IF:$<CXX_COMPILER_FRONTEND_VARIANT:MSVC>,/W4;/utf-8,-Wall;-Wextra;-Wpedantic>
        ${arg_OPTIONS}
    )
    doctest_discover_tests(${target} TEST_PREFIX ${target}. PROPERTIES ${arg_TEST_PROPERTIES})
endfunction()

set(DET_FLOAT_TEST_ARCH native CACHE STRING "The -march value of the native and fast math tests. A cross build cannot use native")

# The tests compile with several flag sets, and every variant must give the same results
if(MSVC)
    # MSVC cannot select the CPU of the build machine. AVX2 is the closest: it also allows FMA
    set(unoptimized_options /Od)
    set(optimized_options /O2)
    set(native_options /O2 /arch:AVX2)
    set(fast_math_options ${native_options} /fp:fast)
else()
    set(unoptimized_options -O0)
    set(optimized_options -O2)
    set(native_options -O3 -march=${DET_FLOAT_TEST_ARCH})
    set(fast_math_options ${native_options} -ffast-math)
endif()

# Adds a test like add_det_float_test, with the flag set of a variant
function(add_test_variant target variant)
    add_det_float_test(${target} OPTIONS ${${variant}_options} ${ARGN})
    # The run-time checks of the MSVC debug build do not work with /O2
    set_target_properties(${target} PROPERTIES MSVC_RUNTIME_CHECKS "")
    if(NOT MSVC)
        # -ffast-math also changes the start code of the program, which the linker selects
        target_link_options(${target} PRIVATE ${${variant}_options})
    endif()
endfunction()

set(unit_test_sources
    test_accuracy.cpp
    test_format.cpp
    test_fp_traits.cpp
    test_ieee_float_inline_asm.cpp
    test_literals.cpp
    test_math_exact.cpp
    test_math_exponential.cpp
    test_math_ratio.cpp
    test_math_rounding.cpp
    test_math_trigonometric.cpp
    test_numbers.cpp
)
add_det_float_test(det_float_unit_test SOURCES ${unit_test_sources})
add_test_variant(det_float_unit_test_fast_math fast_math SOURCES ${unit_test_sources})

# The unit tests have the fast math variant
foreach(variant IN ITEMS unoptimized optimized native)
    add_test_variant(det_float_format_test_${variant} ${variant} SOURCES test_format.cpp)
endforeach()

function(add_determinism_test target variant is_brute_force)
    add_test_variant(${target} ${variant} SOURCES test_determinism.cpp test_constexpr.cpp test_environment.cpp ${ARGN})
    target_compile_definitions(${target} PRIVATE DET_FLOAT_BRUTE_FORCE=${is_brute_force})
endfunction()

foreach(variant IN ITEMS unoptimized optimized native fast_math)
    add_determinism_test(det_float_determinism_test_${variant} ${variant} 0)
endforeach()

if(DET_FLOAT_BRUTE_FORCE_TESTS)
    # Without the unoptimized variant: it needs several times as long as the others together,
    # and the compiler does not rewrite any float operation there
    foreach(variant IN ITEMS optimized native fast_math)
        # Each test uses all CPU threads
        add_determinism_test(det_float_brute_force_test_${variant} ${variant} 1
            TEST_PROPERTIES LABELS brute_force RUN_SERIAL ON
        )
    endforeach()
endif()

# The conversion warnings appear in the code of the caller. CTest runs the compiler directly, which needs the flags of the
# target in a cross build and the environment of Visual Studio on Windows, so only native GCC and Clang builds have these tests
if(NOT CMAKE_CROSSCOMPILING AND NOT CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
    foreach(warning_case RANGE 7)
        set(test_name det_float_conversion_warnings.${warning_case})
        add_test(NAME ${test_name}
            COMMAND ${CMAKE_CXX_COMPILER} ${CMAKE_CXX26_STANDARD_COMPILE_OPTION} -fsyntax-only -Wconversion
                -DWARNING_CASE=${warning_case} -I ${PROJECT_SOURCE_DIR}/src ${CMAKE_CURRENT_SOURCE_DIR}/conversion_warnings.cpp
        )
        # PASS_REGULAR_EXPRESSION replaces the check of the exit code, so an error must also fail
        if(warning_case EQUAL 0)
            set_tests_properties(${test_name} PROPERTIES FAIL_REGULAR_EXPRESSION "warning:")
        else()
            set_tests_properties(${test_name} PROPERTIES
                PASS_REGULAR_EXPRESSION "conversion_warnings.cpp:[0-9:]+ warning: [^\n]*conversion"
                FAIL_REGULAR_EXPRESSION "error:"
            )
        endif()
    endforeach()
endif()
