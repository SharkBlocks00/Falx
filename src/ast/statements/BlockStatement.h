#pragma once

#include <memory>
#include <vector>

#include "../Statement.h"

namespace falx::ast {

/// `{ ... }` - runs its statements in a fresh scope.
class BlockStatement final : public Statement {
public:
    BlockStatement(SourceLocation location, std::vector<std::shared_ptr<Statement>> statements)
        : Statement(std::move(location)), m_statements(std::move(statements)) {}

    [[nodiscard]] const std::vector<std::shared_ptr<Statement>>& getStatements() const { return m_statements; }
    [[nodiscard]] const std::vector<std::shared_ptr<Statement>>& getBody() const { return m_statements; }

    runtime::ExecResult execute(runtime::Interpreter& interpreter, const runtime::EnvPtr& environment) const override;
    void print(std::ostream& os) const override;

private:
    std::vector<std::shared_ptr<Statement>> m_statements;
};

} // namespace falx::ast
