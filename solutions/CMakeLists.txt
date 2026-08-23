cmake_minimum_required(VERSION 3.15)
project(canparse VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_VISIBILITY_PRESET hidden)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Shared is the point: both bindings load it at runtime.
add_library(canparse SHARED src/canparse.c)
target_include_directories(canparse PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>)
target_compile_definitions(canparse PRIVATE CANPARSE_BUILD_SHARED)
set_target_properties(canparse PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR}
    OUTPUT_NAME canparse
    PUBLIC_HEADER include/canparse.h)

if(MSVC)
    target_compile_options(canparse PRIVATE /W4)
else()
    target_compile_options(canparse PRIVATE -Wall -Wextra -Wpedantic)
endif()

# A static copy is handy for the pure-C baseline in the benchmark.
add_library(canparse_static STATIC src/canparse.c)
target_include_directories(canparse_static PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include)

enable_testing()
add_executable(test_canparse tests/test_canparse.c)
target_link_libraries(test_canparse PRIVATE canparse_static)
if(NOT MSVC)
    target_link_libraries(test_canparse PRIVATE m)
endif()
add_test(NAME unit COMMAND test_canparse)

option(CANPARSE_BUILD_BENCH "Build the native benchmark baseline" ON)
if(CANPARSE_BUILD_BENCH)
    add_executable(bench_native bench/bench_native.c)
    target_link_libraries(bench_native PRIVATE canparse_static)
    if(NOT MSVC)
        target_link_libraries(bench_native PRIVATE m)
    endif()
endif()

include(GNUInstallDirs)
install(TARGETS canparse
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    PUBLIC_HEADER DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
