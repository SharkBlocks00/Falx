#pragma once

#include <filesystem>
#include <optional>
#include <string>

namespace falx::cli {

[[nodiscard]] int runFile(const std::filesystem::path& scriptPath);

[[nodiscard]] int repl();

[[nodiscard]] int runTests(const std::optional<std::filesystem::path>& directory, bool updateSnapshots, const std::optional<std::string>& filter);

} // namespace falx::cli
