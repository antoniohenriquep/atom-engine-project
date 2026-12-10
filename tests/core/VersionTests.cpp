#include "atom/core/Version.hpp"

#include <doctest/doctest.h>

#include <string>

TEST_CASE("version string matches the numeric version") {
    const atom::Version v = atom::version();
    const std::string expected =
        std::to_string(v.major) + "." + std::to_string(v.minor) + "." + std::to_string(v.patch);
    CHECK(atom::versionString() == expected);
}
