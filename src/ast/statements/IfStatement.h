#pragma once

#include <memory>
#include <vector>

#include "../Expression.h"
#include "../Statement.h"

namespace falx::ast {

/// `if cond { ... } else ...`. `elseBody` is null, a BlockStatement, or another IfStatement.
class IfStatement final : public Statement {
public:
    IfStatement(SourceLocation location, std::shared_ptr<Expression> condition,
                std::vector<std::shared_ptr<Statement>> statements, std::shared_ptr<Statement> elseBody)
        : Statement(std::move(location)), m_condition(std::move(condition)),
          m_statements(std::move(statements)), m_elseBody(std::move(elseBody)) {}

    [[nodiscard]] const std::shared_ptr<Expression>& getCondition() const { return m_condition; }
    [[nodiscard]] const std::vector<std::shared_ptr<Statement>>& getStatements() const { return m_statements; }
    [[nodiscard]] const std::vector<std::shared_ptr<Statement>>& getBody() const { return m_statements; }
    [[nodiscard]] const std::shared_ptr<Statement>& getElseBody() const { return m_elseBody; }

    runtime::ExecResult execute(runtime::Interpreter& interpreter, const runtime::EnvPtr& environment) const override;
    void print(std::ostream& os) const override;

private:
    std::shared_ptr<Expression> m_condition;
    std::vector<std::shared_ptr<Statement>> m_statements;
    std::shared_ptr<Statement> m_elseBody;
};

} // namespace falx::ast
