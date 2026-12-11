include(FetchContent)

FetchContent_Declare(
    doctest
    GIT_REPOSITORY https://github.com/doctest/doctest.git
    GIT_TAG v2.5.3
    GIT_SHALLOW TRUE
    SYSTEM
)
FetchContent_MakeAvailable(doctest)

add_executable(atom_tests
    main.cpp
    core/GameLoopTests.cpp
    core/VersionTests.cpp
    graphics/SpriteSheetTests.cpp
    graphics/SpriteTests.cpp
    input/InputTests.cpp
    math/VectorTests.cpp
    platform/ResolutionTests.cpp
)
target_link_libraries(atom_tests PRIVATE atom::core doctest::doctest)
# doctest forward-declares std::basic_ostream by default, which recent MSVC
# standard libraries reject (e.g. when printing a std::string_view). Use the
# real standard headers instead.
target_compile_definitions(atom_tests PRIVATE DOCTEST_CONFIG_USE_STD_HEADERS)
atom_set_warnings(atom_tests)

add_test(NAME atom_tests COMMAND atom_tests)
