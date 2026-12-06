#pragma once

#include <memory>

#include "../Expression.h"
#include "../Statement.h"

namespace falx::ast {

class ExpressionStatement final : public Statement {
public:
    ExpressionStatement(SourceLocation location, std::shared_ptr<Expression> expression)
        : Statement(std::move(location)), m_expression(std::move(expression)) {}

    [[nodiscard]] const std::shared_ptr<Expression>& getExpression() const {
        return m_expression;
    }

    runtime::ExecResult execute(runtime::Interpreter& interpreter, const runtime::EnvPtr& environment) const override;
    void print(std::ostream& os) const override;

private:
    std::shared_ptr<Expression> m_expression;
};

} // namespace falx::ast
