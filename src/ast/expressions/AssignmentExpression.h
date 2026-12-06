#pragma once

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../Expression.h"

namespace falx::ast {

class AssignmentExpression final : public Expression {
public:
    AssignmentExpression(SourceLocation location, std::string name, std::shared_ptr<Expression> value): Expression(std::move(location)), m_name(std::move(name)), m_value(std::move(value)) {}

    [[nodiscard]] const std::string& getName() const {
        return m_name;
    }
    [[nodiscard]] const std::shared_ptr<Expression>& getValue() const {
        return m_value;
    }

    [[nodiscard]] runtime::ValuePtr evaluate(runtime::Interpreter& interpreter, const runtime::EnvPtr& environment) const override;
    void print(std::ostream& os) const override;

private:
    std::string m_name;
    std::shared_ptr<Expression> m_value;
};

} // namespace falx::ast
