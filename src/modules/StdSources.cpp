#include "NativeModules.h"
#include "StdSources.h"

namespace falx::modules {

std::optional<std::string_view> stdSource(const std::string_view name) {
    for (const EmbeddedSource& entry : embeddedStdlib()) {
        if (entry.name == name) { return entry.source; }
    }
    return std::nullopt;
}

} // namespace falx::modules
