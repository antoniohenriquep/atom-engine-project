#include "atom/core/Version.hpp"

#define ATOM_STRINGIFY_IMPL(x) #x
#define ATOM_STRINGIFY(x) ATOM_STRINGIFY_IMPL(x)

namespace atom {

Version version() {
    return {ATOM_VERSION_MAJOR, ATOM_VERSION_MINOR, ATOM_VERSION_PATCH};
}

std::string_view versionString() {
    return ATOM_STRINGIFY(ATOM_VERSION_MAJOR) "." ATOM_STRINGIFY(ATOM_VERSION_MINOR) "." ATOM_STRINGIFY(
        ATOM_VERSION_PATCH);
}

} // namespace atom
