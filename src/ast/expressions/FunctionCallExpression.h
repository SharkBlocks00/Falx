#pragma once

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../Expression.h"

namespace falx::ast {

class FunctionCallExpression final : public Expression {
public:
    FunctionCallExpression(SourceLocation location, std::shared_ptr<Expression> callee, std::vector<std::shared_ptr<Expression>> arguments)
        : Expression(std::move(location)), m_callee(std::move(callee)), m_arguments(std::move(arguments)) {}

    [[nodiscard]] const std::shared_ptr<Expression>& getCallee() const {
        return m_callee;
    }
    [[nodiscard]] const std::vector<std::shared_ptr<Expression>>& getArguments() const {
        return m_arguments;
    }

    [[nodiscard]] runtime::ValuePtr evaluate(runtime::Interpreter& interpreter, const runtime::EnvPtr& environment) const override;
    void print(std::ostream& os) const override;

private:
    std::shared_ptr<Expression> m_callee;
    std::vector<std::shared_ptr<Expression>> m_arguments;
};

} // namespace falx::ast
