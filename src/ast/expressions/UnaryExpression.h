#pragma once

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../Expression.h"
#include "../../tokens/Token.h"

namespace falx::ast {

class UnaryExpression final : public Expression {
public:
    UnaryExpression(SourceLocation location, tokens::Token op, std::shared_ptr<Expression> expression)
        : Expression(std::move(location)), m_operator(std::move(op)), m_expression(std::move(expression)) {}

    [[nodiscard]] const tokens::Token& getOperator() const {
        return m_operator;
    }
    [[nodiscard]] const std::shared_ptr<Expression>& getExpression() const {
        return m_expression;
    }

    [[nodiscard]] runtime::ValuePtr evaluate(runtime::Interpreter& interpreter, const runtime::EnvPtr& environment) const override;
    void print(std::ostream& os) const override;

private:
    tokens::Token m_operator;
    std::shared_ptr<Expression> m_expression;
};

} // namespace falx::ast
