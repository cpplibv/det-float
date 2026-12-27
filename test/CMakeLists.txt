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
    target_compile_options(${target} PRIVATE
        $<IF:$<CXX_COMPILER_FRONTEND_VARIANT:MSVC>,/W4,-Wall;-Wextra;-Wpedantic>
        ${arg_OPTIONS}
    )
    doctest_discover_tests(${target} TEST_PREFIX ${target}. PROPERTIES ${arg_TEST_PROPERTIES})
endfunction()

add_det_float_test(det_float_unit_test SOURCES
    test_accuracy.cpp
    test_fp_traits.cpp
    test_ieee_float_inline_asm.cpp
    test_math_exact.cpp
    test_math_exponential.cpp
    test_math_rounding.cpp
    test_math_trigonometric.cpp
    test_numbers.cpp
)

# The determinism test compiles with several flag sets, and every variant must give the same pinned checksums
if(MSVC)
    # MSVC cannot select the CPU of the build machine. AVX2 is the closest: it also allows FMA
    set(unoptimized_options /Od)
    set(optimized_options /O2)
    set(native_options /O2 /arch:AVX2)
    set(fast_math_options ${native_options} /fp:fast)
else()
    set(unoptimized_options -O0)
    set(optimized_options -O2)
    set(native_options -O3 -march=native)
    set(fast_math_options ${native_options} -ffast-math)
endif()

function(add_determinism_test target variant is_brute_force)
    add_det_float_test(${target} SOURCES test_determinism.cpp test_constexpr.cpp OPTIONS ${${variant}_options} ${ARGN})
    target_compile_definitions(${target} PRIVATE DET_FLOAT_BRUTE_FORCE=${is_brute_force})
    # The run-time checks of the MSVC debug build do not work with /O2
    set_target_properties(${target} PROPERTIES MSVC_RUNTIME_CHECKS "")
    if(NOT MSVC)
        # -ffast-math also changes the start code of the program, which the linker selects
        target_link_options(${target} PRIVATE ${${variant}_options})
    endif()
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
