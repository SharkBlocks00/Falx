#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "../runtime/RuntimeFwd.h"

namespace falx::modules {

/// Builds the scope holding the exports of a native module ("math", "random", "fio", "time" or "exceptions").
/// Returns nullptr for an unknown name.
[[nodiscard]] runtime::EnvPtr makeNativeModule(std::string_view name);

/// Source text of an embedded standard library module (`std::name`), if there is one.
[[nodiscard]] std::optional<std::string_view> stdSource(std::string_view name);

} // namespace falx::modules
