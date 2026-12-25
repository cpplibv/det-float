cmake_minimum_required(VERSION 3.25...4.5)

project(sixit-dmath
    VERSION 0.0.1
    DESCRIPTION "Cross-platform deterministic math library"
    HOMEPAGE_URL "https://github.com/VaderDev/sixit-dmath"
    LANGUAGES CXX
)

option(SIXIT_DMATH_INSTALL "Add the install rules of sixit-dmath" ${PROJECT_IS_TOP_LEVEL})
option(SIXIT_DMATH_BUILD_TESTS "Build the tests of sixit-dmath, which downloads Doctest" ${PROJECT_IS_TOP_LEVEL})
option(SIXIT_DMATH_BRUTE_FORCE_TESTS "Add the brute force determinism tests of sixit-dmath" OFF)

add_library(sixit_dmath INTERFACE)
add_library(sixit::dmath ALIAS sixit_dmath)

target_compile_features(sixit_dmath INTERFACE cxx_std_26)

target_sources(sixit_dmath INTERFACE
    FILE_SET HEADERS
    BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}
    FILES
        sixit/core/core.h
        sixit/core/cpual/ieeefloat_inline_asm.h
        sixit/core/guidelines.h
        sixit/core/lwa.h
        sixit/dmath/gamefloat/ieee_float_inline_asm.h
        sixit/dmath/mathf/__cosdf.h
        sixit/dmath/mathf/__rem_pio2_large.h
        sixit/dmath/mathf/__rem_pio2f.h
        sixit/dmath/mathf/__sindf.h
        sixit/dmath/mathf/__tandf.h
        sixit/dmath/mathf/__utils.h
        sixit/dmath/mathf/abs.h
        sixit/dmath/mathf/acos.h
        sixit/dmath/mathf/asin.h
        sixit/dmath/mathf/atan.h
        sixit/dmath/mathf/atan2.h
        sixit/dmath/mathf/ceil.h
        sixit/dmath/mathf/cos.h
        sixit/dmath/mathf/exp.h
        sixit/dmath/mathf/floor.h
        sixit/dmath/mathf/fmod.h
        sixit/dmath/mathf/isfinite.h
        sixit/dmath/mathf/log.h
        sixit/dmath/mathf/log10.h
        sixit/dmath/mathf/mathf.h
        sixit/dmath/mathf/max.h
        sixit/dmath/mathf/min.h
        sixit/dmath/mathf/round.h
        sixit/dmath/mathf/sign.h
        sixit/dmath/mathf/sin.h
        sixit/dmath/mathf/sqrt.h
        sixit/dmath/mathf/tan.h
        sixit/dmath/mathf/trunc.h
        sixit/dmath/numbers.h
        sixit/dmath/traits.h
)

set_target_properties(sixit_dmath PROPERTIES
    EXPORT_NAME dmath
    VERIFY_INTERFACE_HEADER_SETS ${PROJECT_IS_TOP_LEVEL}
)

if(SIXIT_DMATH_INSTALL)
    include(CMakePackageConfigHelpers)
    include(GNUInstallDirs)

    set(package_dir ${CMAKE_INSTALL_DATADIR}/cmake/sixit-dmath)
    set(version_file ${CMAKE_CURRENT_BINARY_DIR}/sixit-dmathConfigVersion.cmake)

    # The headers get their own include root, because a separate sixit/core has the same file names
    install(TARGETS sixit_dmath
        EXPORT sixit-dmath
        FILE_SET HEADERS DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/sixit-dmath
    )

    # The library has no dependencies, so the export file is the whole package config file.
    # It includes every <name>-*.cmake next to it: the name sixit-dmath-config would match the version file
    install(EXPORT sixit-dmath
        FILE sixit-dmathConfig.cmake
        NAMESPACE sixit::
        DESTINATION ${package_dir}
    )

    # Any release below 0.1.0 can change the API
    write_basic_package_version_file(${version_file}
        COMPATIBILITY ExactVersion
        ARCH_INDEPENDENT
    )
    install(FILES ${version_file} DESTINATION ${package_dir})

    install(FILES LICENSE THIRD-PARTY-NOTICES
        DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/sixit-dmath
    )
endif()

if(SIXIT_DMATH_BUILD_TESTS)
    enable_testing()
    add_subdirectory(test)
endif()
