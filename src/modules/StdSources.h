#pragma once

#include <span>
#include <string_view>

namespace falx::modules {

struct EmbeddedSource {
    std::string_view name;   // e.g. "math"
    std::string_view source; // contents of math.flx
};

/// Generated at build time by cmake/EmbedStdlib.cmake from src/modules/stdlib/*.flx.
[[nodiscard]] std::span<const EmbeddedSource> embeddedStdlib();

} // namespace falx::modules
