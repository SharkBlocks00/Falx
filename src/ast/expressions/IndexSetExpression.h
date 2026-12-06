#pragma once

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../Expression.h"
#include "../../tokens/Token.h"

namespace falx::ast {

class IndexSetExpression final : public Expression {
public:
    IndexSetExpression(SourceLocation location, std::shared_ptr<Expression> object, std::shared_ptr<Expression> index, std::shared_ptr<Expression> value, std::optional<tokens::Token> op = std::nullopt)
        : Expression(std::move(location)), m_object(std::move(object)), m_index(std::move(index)), m_value(std::move(value)), m_operator(std::move(op)) {}

    [[nodiscard]] const std::shared_ptr<Expression>& getObject() const {
        return m_object;
    }
    [[nodiscard]] const std::shared_ptr<Expression>& getIndex() const {
        return m_index;
    }
    [[nodiscard]] const std::shared_ptr<Expression>& getValue() const {
        return m_value;
    }
    [[nodiscard]] const std::optional<tokens::Token>& getOperator() const {
        return m_operator;
    }

    [[nodiscard]] runtime::ValuePtr evaluate(runtime::Interpreter& interpreter, const runtime::EnvPtr& environment) const override;
    void print(std::ostream& os) const override;

private:
    std::shared_ptr<Expression> m_object;
    std::shared_ptr<Expression> m_index;
    std::shared_ptr<Expression> m_value;
    std::optional<tokens::Token> m_operator;
};

} // namespace falx::ast
