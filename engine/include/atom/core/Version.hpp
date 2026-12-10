#pragma once

#include <string_view>

namespace atom {

struct Version {
    int major = 0;
    int minor = 0;
    int patch = 0;
};

// Version of the engine, taken from the project() call in CMakeLists.txt.
Version version();

// Same version as text, e.g. "0.1.0".
std::string_view versionString();

} // namespace atom
