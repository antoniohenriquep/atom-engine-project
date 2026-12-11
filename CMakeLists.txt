cmake_minimum_required(VERSION 3.24)
project(AtomEngine VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(ATOM_BUILD_EXAMPLES "Build the example programs" ON)
option(ATOM_BUILD_TESTS "Build the unit tests" ON)
option(ATOM_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

# Platform backend selection.
#   SDL3     -> public backend shipped in this repository (platform/sdl3).
#   EXTERNAL -> backend that lives outside this repository (e.g. a private
#               console port). ATOM_PLATFORM_DIR must point to a folder whose
#               CMakeLists.txt defines the target `atom_platform`.
set(ATOM_PLATFORM "SDL3" CACHE STRING "Platform backend: SDL3 or EXTERNAL")
set_property(CACHE ATOM_PLATFORM PROPERTY STRINGS SDL3 EXTERNAL)
set(ATOM_PLATFORM_DIR "" CACHE PATH "External platform backend (used when ATOM_PLATFORM=EXTERNAL)")

include(cmake/AtomAssets.cmake)
include(cmake/AtomWarnings.cmake)

# Engine core: pure C++, no platform dependencies.
add_subdirectory(engine)

# Platform backend.
if(ATOM_PLATFORM STREQUAL "SDL3")
    add_subdirectory(platform/sdl3)
elseif(ATOM_PLATFORM STREQUAL "EXTERNAL")
    if(NOT EXISTS "${ATOM_PLATFORM_DIR}/CMakeLists.txt")
        message(FATAL_ERROR "ATOM_PLATFORM=EXTERNAL requires ATOM_PLATFORM_DIR to point to a folder with a CMakeLists.txt")
    endif()
    add_subdirectory("${ATOM_PLATFORM_DIR}" "${CMAKE_BINARY_DIR}/platform_external")
else()
    message(FATAL_ERROR "Unknown ATOM_PLATFORM '${ATOM_PLATFORM}' (expected SDL3 or EXTERNAL)")
endif()

if(NOT TARGET atom_platform)
    message(FATAL_ERROR "The platform backend must define the target `atom_platform`")
endif()

if(ATOM_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

if(ATOM_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
