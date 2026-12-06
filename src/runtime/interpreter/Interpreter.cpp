#include "Interpreter.h"

#include <iostream>

#include "../../ast/Statement.h"
#include "../../diagnostics/exceptions/runtime/FalxRuntimeException.h"
#include "../environment/Environment.h"
#include "../functions/Builtins.h"
#include "../modules/ModuleLoader.h"

namespace falx::runtime {

Interpreter::Interpreter(std::filesystem::path projectDirectory)
    : m_globals(Environment::create()),
      m_moduleLoader(std::make_unique<ModuleLoader>(*this, std::move(projectDirectory))),
      m_out(&std::cout),
      m_in(&std::cin) {
    runtime::registerBuiltins(*this);
}

Interpreter::~Interpreter() = default;

void Interpreter::interpret(const std::vector<std::shared_ptr<ast::Statement>>& program, const std::optional<std::filesystem::path>& file) {
    const std::optional<std::filesystem::path> previous = m_currentFile;
    m_currentFile = file;
    try {
        execute(program, m_globals);
    } catch (...) {
        m_currentFile = previous;
        throw;
    }
    m_currentFile = previous;
}

void Interpreter::execute(const std::vector<std::shared_ptr<ast::Statement>>& program, const EnvPtr& environment, const EnvPtr& exports) {
    // Taking the environment as a parameter lets modules run in a scope of their own.
    for (const auto& statement : program) {
        try {
            static_cast<void>(statement->executeTopLevel(*this, environment, exports));
        } catch (diagnostics::RecursionDepthExceededException& e) {
            e.withLocation(statement->getSourceLocation());
            throw;
        }
    }
}

void Interpreter::checkCancelled() const {
    if (m_cancel != nullptr && m_cancel->load(std::memory_order_relaxed)) { throw ExecutionCancelled{}; }
}

Interpreter::CallFrame::CallFrame(Interpreter& interpreter) : m_interpreter(interpreter) {
    interpreter.checkCancelled();
    if (interpreter.m_depth >= kMaxRecursionDepth) {
        throw diagnostics::RecursionDepthExceededException(kMaxRecursionDepth);
    }
    ++interpreter.m_depth;
}

Interpreter::CallFrame::~CallFrame() {
    --m_interpreter.m_depth;
}

} // namespace falx::runtime
