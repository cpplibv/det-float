add_executable(det_float_benchmark benchmark.cpp)
target_link_libraries(det_float_benchmark PRIVATE det-float::det-float)
target_compile_options(det_float_benchmark PRIVATE
    $<IF:$<CXX_COMPILER_FRONTEND_VARIANT:MSVC>,/W4,-Wall;-Wextra;-Wpedantic>
)
