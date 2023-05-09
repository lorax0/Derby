cmake_minimum_required(VERSION 3.25)

project(Derby
    VERSION 1.0.0
    DESCRIPTION "Schelling's segregation model with Legia and Polonia fans in Warsaw"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(DERBY_BUILD_TESTS "Build the unit tests" ${PROJECT_IS_TOP_LEVEL})
option(DERBY_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)
option(DERBY_SANITIZE "Build with AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(DERBY_FUZZ "Build the libFuzzer targets (Clang only)" OFF)
option(DERBY_BUILD_BENCHMARKS "Build the Google Benchmark programs" OFF)
option(DERBY_COVERAGE "Build with coverage instrumentation (GCC or Clang)" OFF)

add_library(derby_warnings INTERFACE)
if(MSVC)
    target_compile_options(derby_warnings INTERFACE /W4 /permissive- /utf-8)
    if(DERBY_WARNINGS_AS_ERRORS)
        target_compile_options(derby_warnings INTERFACE /WX)
    endif()
else()
    target_compile_options(derby_warnings INTERFACE
        -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion
        -Wnon-virtual-dtor -Wold-style-cast -Wimplicit-fallthrough)
    if(DERBY_WARNINGS_AS_ERRORS)
        target_compile_options(derby_warnings INTERFACE -Werror)
    endif()
endif()

if(DERBY_SANITIZE AND NOT MSVC)
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
    add_link_options(-fsanitize=address,undefined)
endif()

if(DERBY_COVERAGE AND NOT MSVC)
    add_compile_options(--coverage -O0 -g)
    add_link_options(--coverage)
endif()

add_subdirectory(src/core)

if(EMSCRIPTEN)
    add_subdirectory(src/web)
else()
    add_subdirectory(src/cli)
    add_subdirectory(tools)
endif()

if(DERBY_BUILD_BENCHMARKS AND NOT EMSCRIPTEN)
    add_subdirectory(bench)
endif()

if(DERBY_FUZZ)
    add_subdirectory(fuzz)
endif()

if(DERBY_BUILD_TESTS AND NOT EMSCRIPTEN)
    enable_testing()
    add_subdirectory(tests)
endif()
