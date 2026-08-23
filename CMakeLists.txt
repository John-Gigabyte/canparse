cmake_minimum_required(VERSION 3.28)
project(canparse VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

# ---------------------------------------------------------------- step 2
# This much is enough to build and run the tests. Start here.
add_library(canparse_static STATIC src/canparse.c)
target_include_directories(canparse_static PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include)

if(MSVC)
    target_compile_options(canparse_static PRIVATE /W4)
else()
    target_compile_options(canparse_static PRIVATE -Wall -Wextra -Wpedantic)
endif()

enable_testing()
add_executable(test_canparse tests/test_canparse.c)
target_link_libraries(test_canparse PRIVATE canparse_static)
if(NOT MSVC)
    target_link_libraries(test_canparse PRIVATE m)
endif()
add_test(NAME unit COMMAND test_canparse)

# --------------------------------------------------------------- step 13
# TODO(step 13): add the SHARED library target. This is the artifact both
# bindings load at runtime, and it does not exist yet.
#
# You need four things, and each one is there for a reason you should be able
# to state:
#
#   add_library(canparse SHARED src/canparse.c)
#
#   target_compile_definitions(... PRIVATE CANPARSE_BUILD_SHARED)
#       -> flips on __declspec(dllexport) for MSVC. Without it you get a .dll
#          with no exported symbols, and the failure appears on Windows CI
#          three steps later rather than here.
#
#   set(CMAKE_POSITION_INDEPENDENT_CODE ON)
#       -> required to link a .so at all on Linux.
#
#   set(CMAKE_C_VISIBILITY_PRESET hidden)
#       -> exports ONLY your CANP_API symbols instead of everything with
#          external linkage. Verify with:
#             nm -D --defined-only build/libcanparse.so | grep canp_
#
# Keep canparse_static above for the test and bench binaries so they are not
# affected by the visibility setting.

# --------------------------------------------------------------- step 21
# TODO(step 21): add the bench_native executable once bench/bench_native.c
# has something in it. Link it against canparse_static.
#
# option(CANPARSE_BUILD_BENCH "Build the native benchmark baseline" ON)

# --------------------------------------------------------------- step 13
# TODO(step 13): install rules, so `cmake --install build` puts the shared
# library and header somewhere the bindings can find them.
# include(GNUInstallDirs)
