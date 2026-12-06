#include <iostream>
#include <string>
#include <vector>

#include "cli/ArgumentHandler.h"
#include "cli/Runner.h"

#ifdef _WIN32
#include <windows.h>
#endif

int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8); // Falx source and output are UTF-8
#endif

    using namespace falx::cli;

    const Arguments arguments = ArgumentHandler(std::vector<std::string>(argv + 1, argv + argc)).handleArguments();

    if (!arguments.error.empty()) {
        std::cerr << ArgumentHandler::usage() << "falx: error: " << arguments.error << '\n';
        return 2;
    }

    switch (arguments.command) {
        case Command::Version: std::cout << "Falx v0.3.0\n"; return 0;
        case Command::Help: std::cout << ArgumentHandler::usage(); return 0;
        case Command::Run: return runFile(arguments.file);
        case Command::Test: return runTests(arguments.testDirectory, arguments.updateSnapshots, arguments.filter);
        case Command::Repl: return repl();
    }
    return 0;
}
