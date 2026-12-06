#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace falx::cli {

enum class Command { Repl, Run, Test, Version, Help };

struct Arguments {
    Command command{Command::Repl};
    std::filesystem::path file;                  // run
    bool updateSnapshots{false};                 // test
    std::optional<std::string> filter;           // test
    std::optional<std::filesystem::path> testDirectory; // test
    std::string error;                           // non-empty if the arguments were invalid
};

/// Parses the command line:
///   falx                          start the REPL
///   falx run <file>               (aliases: --file, -f)
///   falx test [--filter text] [--update-snapshots] [--dir path]   (alias: -t)
///   falx --version | -v           falx --help | -h
class ArgumentHandler {
public:
    explicit ArgumentHandler(std::vector<std::string> arguments) : m_arguments(std::move(arguments)) {}

    /// Never throws for bad input: problems are reported through `Arguments::error`.
    [[nodiscard]] Arguments handleArguments() const;

    [[nodiscard]] static std::string usage();

private:
    std::vector<std::string> m_arguments; // without the program name
};

} // namespace falx::cli
