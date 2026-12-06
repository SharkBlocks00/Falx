#pragma once

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../../Expression.h"

namespace falx::ast {

class ArrayLiteral final : public Expression {
public:
    ArrayLiteral(SourceLocation location, std::vector<std::shared_ptr<Expression>> elements) : Expression(std::move(location)), m_elements(std::move(elements)) {}

    [[nodiscard]] const std::vector<std::shared_ptr<Expression>>& getElements() const {
        return m_elements;
    }

    [[nodiscard]] runtime::ValuePtr evaluate(runtime::Interpreter& interpreter, const runtime::EnvPtr& environment) const override;
    void print(std::ostream& os) const override;

private:
    std::vector<std::shared_ptr<Expression>> m_elements;
};

} // namespace falx::ast
