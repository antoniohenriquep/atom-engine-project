# atom_core: the engine itself. Pure C++20, no platform code, so it can be
# unit tested without a window.
add_library(atom_core
    src/core/GameLoop.cpp
    src/core/Version.cpp
    src/graphics/Sprite.cpp
    src/graphics/SpriteSheet.cpp
)
add_library(atom::core ALIAS atom_core)

target_include_directories(atom_core PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
target_compile_features(atom_core PUBLIC cxx_std_20)
target_compile_definitions(atom_core PRIVATE
    ATOM_VERSION_MAJOR=${PROJECT_VERSION_MAJOR}
    ATOM_VERSION_MINOR=${PROJECT_VERSION_MINOR}
    ATOM_VERSION_PATCH=${PROJECT_VERSION_PATCH}
)
atom_set_warnings(atom_core)

# atom_engine: what a game links against. Adds atom::run(), which glues the
# core to whichever platform backend was selected (the `atom_platform` target,
# defined by platform/sdl3 or by an external backend).
add_library(atom_engine
    src/app/Run.cpp
)
add_library(atom::engine ALIAS atom_engine)
target_link_libraries(atom_engine PUBLIC atom_core atom_platform)
atom_set_warnings(atom_engine)
