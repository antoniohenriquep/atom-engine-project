# SDL3 platform backend: the only place in the repository allowed to include SDL.
include(FetchContent)

option(ATOM_USE_SYSTEM_SDL3 "Use an installed SDL3 instead of downloading it" OFF)

if(ATOM_USE_SYSTEM_SDL3)
    # 3.4 is the first version that can load PNG images without SDL_image.
    find_package(SDL3 3.4 REQUIRED CONFIG)
else()
    set(SDL_SHARED OFF CACHE BOOL "" FORCE)
    set(SDL_STATIC ON CACHE BOOL "" FORCE)
    set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
    set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        SDL3
        GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
        GIT_TAG release-3.4.22
        GIT_SHALLOW TRUE
        EXCLUDE_FROM_ALL
        SYSTEM
    )
    FetchContent_MakeAvailable(SDL3)
endif()

add_library(atom_platform
    src/Sdl3Platform.cpp
    src/Sdl3Renderer.cpp
)
add_library(atom::platform ALIAS atom_platform)

target_link_libraries(atom_platform
    PUBLIC atom::core
    PRIVATE SDL3::SDL3
)
atom_set_warnings(atom_platform)
