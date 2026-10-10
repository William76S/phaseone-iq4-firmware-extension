cmake_minimum_required(VERSION 3.16)
project(iq4_extension_host_tests VERSION 7.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
enable_testing()
# These portable host libraries test geometry and image operations.
# The actual AArch64 firmware build is tools/repro/build.py.
add_subdirectory(src/core)
add_subdirectory(src/display)
