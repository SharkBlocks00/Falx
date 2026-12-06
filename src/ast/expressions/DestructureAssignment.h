#pragma once

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../Expression.h"
#include "VariableExpression.h"

namespace falx::ast {

class DestructureAssignment final : public Expression {
public:
    DestructureAssignment(SourceLocation location, std::vector<std::shared_ptr<VariableExpression>> targets, std::shared_ptr<Expression> value)
        : Expression(std::move(location)), m_targets(std::move(targets)), m_value(std::move(value)) {}
    [[nodiscard]] const std::vector<std::shared_ptr<VariableExpression>>& getTargets() const { return m_targets; }
    [[nodiscard]] const std::shared_ptr<Expression>& getValue() const { return m_value; }

    [[nodiscard]] runtime::ValuePtr evaluate(runtime::Interpreter& interpreter, const runtime::EnvPtr& environment) const override;
    void print(std::ostream& os) const override;

    /// Returns the elements of `value`, provided it is a tuple with exactly `count` elements.
    [[nodiscard]] static const runtime::ValueList& unpack(const runtime::ValuePtr& value, std::size_t count, const SourceLocation& location);

private:
    std::vector<std::shared_ptr<VariableExpression>> m_targets;
    std::shared_ptr<Expression> m_value;
};

} // namespace falx::ast
