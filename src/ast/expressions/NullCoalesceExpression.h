#pragma once

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../Expression.h"

namespace falx::ast {

class NullCoalesceExpression final : public Expression {
public:
    NullCoalesceExpression(SourceLocation location, std::shared_ptr<Expression> left, std::shared_ptr<Expression> right)
        : Expression(std::move(location)), m_left(std::move(left)), m_right(std::move(right)) {}

    [[nodiscard]] const std::shared_ptr<Expression>& getLeft() const {
        return m_left;
    }
    [[nodiscard]] const std::shared_ptr<Expression>& getRight() const {
        return m_right;
    }

    [[nodiscard]] runtime::ValuePtr evaluate(runtime::Interpreter& interpreter, const runtime::EnvPtr& environment) const override;
    void print(std::ostream& os) const override;

private:
    std::shared_ptr<Expression> m_left;
    std::shared_ptr<Expression> m_right;
};

} // namespace falx::ast
