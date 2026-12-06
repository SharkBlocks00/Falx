#pragma once

#include <filesystem>
#include <optional>
#include <string>

namespace falx::cli {

/// Lexes, parses, type-checks and runs `scriptPath`. Returns the process exit code.
[[nodiscard]] int runFile(const std::filesystem::path& scriptPath);

/// Interactive prompt. Returns the process exit code.
[[nodiscard]] int repl();

/// Runs every test under `directory` (see TestRunner.h). Returns the process exit code.
[[nodiscard]] int runTests(const std::optional<std::filesystem::path>& directory, bool updateSnapshots, const std::optional<std::string>& filter);

} // namespace falx::cli
