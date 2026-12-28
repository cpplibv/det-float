# Toolchain file for RISC-V64 on Debian and Ubuntu. QEMU runs the tests.
# Needs the packages g++-riscv64-linux-gnu and qemu-user. CMAKE_CXX_COMPILER can also select Clang
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR riscv64)

if(NOT CMAKE_CXX_COMPILER)
    set(CMAKE_CXX_COMPILER riscv64-linux-gnu-g++)
endif()
# Only Clang uses it, because each GCC has one target
set(CMAKE_CXX_COMPILER_TARGET riscv64-linux-gnu)

set(CMAKE_FIND_ROOT_PATH /usr/riscv64-linux-gnu)
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)

set(CMAKE_CROSSCOMPILING_EMULATOR qemu-riscv64 -cpu max -L /usr/riscv64-linux-gnu)
# The vector extension, and Zfa, which has instructions for float constants
set(DET_FLOAT_TEST_ARCH rv64gcv_zfa CACHE STRING "")
