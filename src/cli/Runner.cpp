#include "Runner.h"

#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>

#include "../diagnostics/DiagnosticFactory.h"
#include "../diagnostics/exceptions/AllExceptions.h"
#include "../diagnostics/printer/DiagnosticPrinter.hpp"
#include "../lexer/Lexer.h"
#include "../parser/Parser.h"
#include "../runtime/functions/Callable.h"
#include "../runtime/interpreter/Interpreter.h"
#include "../runtime/environment/Environment.h"
#include "../runtime/objects/FalxNull.h"
#include "../types/TypeChecker.h"
#include "../types/builtins/Builtins.h"

namespace falx::cli {

namespace {

void report(const diagnostics::FalxException& exception, const std::string& source) {
    diagnostics::DiagnosticPrinter::print(diagnostics::createDiagnostic(exception), source);
}

} // namespace

int runFile(const std::filesystem::path& scriptPath) {
    std::ifstream file(scriptPath, std::ios::binary);
    if (!file) {
        report(diagnostics::FileNotFoundException(scriptPath.string()), "");
        return 1;
    }
    std::ostringstream buffer;
    buffer << file.rdbuf();
    const std::string source = buffer.str();

    try {
        const auto tokens = lexer::Lexer(source, scriptPath.filename().string()).lex();
        const auto statements = parser::Parser(tokens).parse();

        const std::filesystem::path directory = scriptPath.has_parent_path() ? scriptPath.parent_path() : std::filesystem::path(".");
        types::TypeChecker(directory, std::filesystem::absolute(scriptPath)).check(statements);

        runtime::Interpreter interpreter(directory);
        interpreter.interpret(statements, std::filesystem::absolute(scriptPath));
        return 0;
    } catch (const diagnostics::FalxException& e) {
        report(e, source);
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "internal error: " << e.what() << '\n';
        return 1;
    }
}

int repl() {
    runtime::Interpreter interpreter(std::filesystem::current_path());

    // `exit()` only exists in the REPL.
    const auto shouldExit = std::make_shared<bool>(false);
    interpreter.globals()->define("exit", runtime::makeNative("exit", 0, true, [shouldExit](runtime::Interpreter&, runtime::ValueList&) {
        *shouldExit = true;
        return runtime::makeNull();
    }), false);

    // One checker for the whole session, so earlier lines stay in scope for later ones.
    types::TypeChecker typeChecker(std::filesystem::current_path());
    typeChecker.defineBuiltin("exit", types::parseType("() -> void"));

    std::cout << "Falx REPL\nType 'exit()' to exit\n";

    std::string line;
    while (!*shouldExit) {
        std::cout << ">> " << std::flush;
        if (!std::getline(std::cin, line)) {
            std::cout << '\n';
            break;
        }
        if (line.find_first_not_of(" \t\r\n") == std::string::npos) { continue; }

        try {
            const auto tokens = lexer::Lexer(line, "REPL").lex();
            const auto statements = parser::Parser(tokens).parse();
            typeChecker.check(statements);
            interpreter.interpret(statements);
        } catch (const diagnostics::FalxException& e) {
            report(e, line);
        } catch (const std::exception& e) {
            std::cerr << "internal error: " << e.what() << '\n';
        }
    }
    return 0;
}

} // namespace falx::cli
