cmake_minimum_required(VERSION 3.25...4.5)

project(det-float
    VERSION 0.0.1
    DESCRIPTION "Cross-platform deterministic math library"
    HOMEPAGE_URL "https://github.com/cpplibv/det-float"
    LANGUAGES CXX
)

option(DET_FLOAT_INSTALL "Add the install rules of Det Float" ${PROJECT_IS_TOP_LEVEL})
option(DET_FLOAT_BUILD_TESTS "Build the tests of Det Float, which downloads Doctest" ${PROJECT_IS_TOP_LEVEL})
option(DET_FLOAT_BRUTE_FORCE_TESTS "Add the brute force determinism tests of Det Float" OFF)
option(DET_FLOAT_BUILD_BENCHMARKS "Build the benchmark of Det Float against float" ${PROJECT_IS_TOP_LEVEL})

add_library(det_float INTERFACE)
add_library(det-float::det-float ALIAS det_float)

target_compile_features(det_float INTERFACE cxx_std_26)

target_sources(det_float INTERFACE
    FILE_SET HEADERS
    BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/src
    FILES
        src/det_float/detail/asm_operations.hpp
        src/det_float/detail/guidelines.hpp
        src/det_float/detail/ieee_double_inline_asm.hpp
        src/det_float/environment.hpp
        src/det_float/format.hpp
        src/det_float/ieee_float_inline_asm.hpp
        src/det_float/literals.hpp
        src/det_float/math.hpp
        src/det_float/math/abs.hpp
        src/det_float/math/acos.hpp
        src/det_float/math/asin.hpp
        src/det_float/math/atan.hpp
        src/det_float/math/atan2.hpp
        src/det_float/math/ceil.hpp
        src/det_float/math/copysign.hpp
        src/det_float/math/cos.hpp
        src/det_float/math/decompose.hpp
        src/det_float/math/detail/angle_reduction.hpp
        src/det_float/math/detail/asin_acos.hpp
        src/det_float/math/detail/sin_cos.hpp
        src/det_float/math/detail/utils.hpp
        src/det_float/math/exp.hpp
        src/det_float/math/floor.hpp
        src/det_float/math/fmod.hpp
        src/det_float/math/isfinite.hpp
        src/det_float/math/isinf.hpp
        src/det_float/math/isnan.hpp
        src/det_float/math/log.hpp
        src/det_float/math/log10.hpp
        src/det_float/math/max.hpp
        src/det_float/math/min.hpp
        src/det_float/math/ratio.hpp
        src/det_float/math/round.hpp
        src/det_float/math/sign.hpp
        src/det_float/math/signbit.hpp
        src/det_float/math/sin.hpp
        src/det_float/math/sqrt.hpp
        src/det_float/math/tan.hpp
        src/det_float/math/trunc.hpp
        src/det_float/traits.hpp
)

set_target_properties(det_float PROPERTIES
    EXPORT_NAME det-float
    VERIFY_INTERFACE_HEADER_SETS ${PROJECT_IS_TOP_LEVEL}
)

if(DET_FLOAT_INSTALL)
    include(CMakePackageConfigHelpers)
    include(GNUInstallDirs)

    set(package_dir ${CMAKE_INSTALL_DATADIR}/cmake/det-float)
    set(version_file ${CMAKE_CURRENT_BINARY_DIR}/det-floatConfigVersion.cmake)

    install(TARGETS det_float
        EXPORT det-float
        FILE_SET HEADERS
    )

    # The library has no dependencies, so the export file is the whole package config file.
    # It includes every <name>-*.cmake next to it: the name det-float-config would match the version file
    install(EXPORT det-float
        FILE det-floatConfig.cmake
        NAMESPACE det-float::
        DESTINATION ${package_dir}
    )

    # Any release below 0.1.0 can change the API
    write_basic_package_version_file(${version_file}
        COMPATIBILITY ExactVersion
        ARCH_INDEPENDENT
    )
    install(FILES ${version_file} DESTINATION ${package_dir})

    install(FILES LICENSE THIRD-PARTY-NOTICES
        DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/det-float
    )
endif()

if(DET_FLOAT_BUILD_TESTS)
    enable_testing()
    add_subdirectory(test)
endif()

if(DET_FLOAT_BUILD_BENCHMARKS)
    add_subdirectory(benchmark)
endif()
