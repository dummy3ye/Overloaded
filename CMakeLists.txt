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

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(CompilerWarnings)
include(Platform)
include(Dependencies)

add_subdirectory(src)

if(OVERLOADED_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

install(TARGETS overloaded RUNTIME DESTINATION .)
install(DIRECTORY assets DESTINATION .)
