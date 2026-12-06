#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "../runtime/RuntimeFwd.h"

namespace falx::modules {

[[nodiscard]] runtime::EnvPtr makeNativeModule(std::string_view name);

[[nodiscard]] std::optional<std::string_view> stdSource(std::string_view name);

} // namespace falx::modules
