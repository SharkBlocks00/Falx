#pragma once

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../Expression.h"
#include "../../tokens/Token.h"

namespace falx::ast {

class BinaryExpression final : public Expression {
public:
    BinaryExpression(SourceLocation location, std::shared_ptr<Expression> left, tokens::Token op, std::shared_ptr<Expression> right)
        : Expression(std::move(location)), m_left(std::move(left)), m_operator(std::move(op)), m_right(std::move(right)) {}
    [[nodiscard]] const std::shared_ptr<Expression>& getLeft() const { return m_left; }
    [[nodiscard]] const std::shared_ptr<Expression>& getRight() const { return m_right; }
    [[nodiscard]] const tokens::Token& getOperator() const { return m_operator; }

    [[nodiscard]] runtime::ValuePtr evaluate(runtime::Interpreter& interpreter, const runtime::EnvPtr& environment) const override;
    void print(std::ostream& os) const override;

    /// Applies a binary operator to two evaluated operands (also used by compound assignment).
    [[nodiscard]] static runtime::ValuePtr applyOperator(tokens::TokenKind operatorKind, const runtime::ValuePtr& leftValue, const runtime::ValuePtr& rightValue);

private:
    std::shared_ptr<Expression> m_left;
    tokens::Token m_operator;
    std::shared_ptr<Expression> m_right;
};

} // namespace falx::ast
