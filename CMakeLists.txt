cmake_minimum_required(VERSION 3.24)

project(Overloaded
    VERSION 0.1.0
    DESCRIPTION "First person endless fall through a black shaft full of neon rotors"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(OVERLOADED_ENABLE_AUDIO "Build the procedural audio engine (miniaudio)" ON)
option(OVERLOADED_BUILD_TESTS "Build the unit tests" ON)
option(OVERLOADED_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)
option(OVERLOADED_ENABLE_CLANG_TIDY "Run clang-tidy while compiling project targets" OFF)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(CompilerWarnings)
include(Platform)
include(Dependencies)

if(OVERLOADED_ENABLE_CLANG_TIDY)
    find_program(OVERLOADED_CLANG_TIDY_EXECUTABLE NAMES clang-tidy)
    if(NOT OVERLOADED_CLANG_TIDY_EXECUTABLE)
        message(FATAL_ERROR "OVERLOADED_ENABLE_CLANG_TIDY is ON, but clang-tidy was not found")
    endif()
    set(CMAKE_CXX_CLANG_TIDY
        "${OVERLOADED_CLANG_TIDY_EXECUTABLE};--config-file=${CMAKE_CURRENT_SOURCE_DIR}/.clang-tidy")
endif()

add_subdirectory(src)

if(OVERLOADED_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

install(TARGETS overloaded RUNTIME DESTINATION .)
install(DIRECTORY assets DESTINATION .)
