#pragma once

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../Expression.h"

namespace falx::ast {

class VariableExpression final : public Expression {
public:
    VariableExpression(SourceLocation location, std::string name) : Expression(std::move(location)), m_name(std::move(name)) {}

    [[nodiscard]] const std::string& getName() const {
        return m_name;
    }

    [[nodiscard]] runtime::ValuePtr evaluate(runtime::Interpreter& interpreter, const runtime::EnvPtr& environment) const override;
    void print(std::ostream& os) const override;

private:
    std::string m_name;
};

} // namespace falx::ast
