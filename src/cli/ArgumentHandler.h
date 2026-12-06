#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace falx::cli {

enum class Command { Repl, Run, Test, Version, Help };

struct Arguments {
    Command command{Command::Repl};
    std::filesystem::path file;
    bool updateSnapshots{false};
    std::optional<std::string> filter;
    std::optional<std::filesystem::path> testDirectory;
    std::string error;
};

class ArgumentHandler {
public:
    explicit ArgumentHandler(std::vector<std::string> arguments) : m_arguments(std::move(arguments)) {}

    [[nodiscard]] Arguments handleArguments() const;

    [[nodiscard]] static std::string usage();

private:
    std::vector<std::string> m_arguments;
};

} // namespace falx::cli
