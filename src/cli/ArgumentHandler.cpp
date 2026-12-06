#include "ArgumentHandler.h"

namespace falx::cli {

std::string ArgumentHandler::usage() {
    return "usage: falx [-h] [--version] {run,test} ...\n"
           "\n"
           "The Falx programming language\n"
           "\n"
           "commands:\n"
           "  run <file>                  run a Falx script (aliases: --file, -f)\n"
           "  test [--filter text]        run the test suite (alias: -t)\n"
           "       [--update-snapshots]   rewrite the .out snapshots of passing tests\n"
           "       [--dir path]           test directory (default: ./tests)\n"
           "\n"
           "With no command, an interactive REPL is started.\n";
}

Arguments ArgumentHandler::handleArguments() const {
    Arguments result;
    if (m_arguments.empty()) { return result; }

    const std::string& first = m_arguments.front();

    if (first == "--version" || first == "-v") {
        result.command = Command::Version; return result;
    }
    if (first == "--help" || first == "-h") {
        result.command = Command::Help; return result;
    }

    if (first == "run" || first == "--file" || first == "-f") {
        result.command = Command::Run;
        if (m_arguments.size() < 2) {
            result.error = "the following arguments are required: file"; return result;
        }
        if (m_arguments.size() > 2) {
            result.error = "unrecognized arguments: " + m_arguments[2]; return result;
        }

        result.file = m_arguments[1];

        return result;
    }

    if (first == "test" || first == "-t") {
        result.command = Command::Test;
        for (std::size_t i = 1; i < m_arguments.size(); ++i) {
            const std::string& argument = m_arguments[i];

            const auto value = [&](const std::string& flag) -> const std::string* {
                if (i + 1 >= m_arguments.size()) {
                    result.error = "argument " + flag + ": expected one argument"; return nullptr;
                }
                return &m_arguments[++i];
            };

            if (argument == "--update-snapshots") {
                result.updateSnapshots = true;
            } else if (argument == "--filter") {
                const std::string* text = value(argument);
                if (text == nullptr) { return result; }
                result.filter = *text;
            } else if (argument == "--dir") {
                const std::string* path = value(argument);
                if (path == nullptr) { return result; }
                result.testDirectory = *path;
            } else {
                result.error = "unrecognized arguments: " + argument;
                return result;
            }
        }

        return result;
    }

    result.error = "invalid choice: '" + first + "' (choose from 'run', 'test')";
    return result;
}

} // namespace falx::cli
