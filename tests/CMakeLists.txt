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
    core/VersionTests.cpp
)
target_link_libraries(atom_tests PRIVATE atom::core doctest::doctest)
atom_set_warnings(atom_tests)

add_test(NAME atom_tests COMMAND atom_tests)
