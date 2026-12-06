#pragma once

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../../Expression.h"

namespace falx::ast {

class MapLiteral final : public Expression {
public:
    /// `values` keeps source order; a repeated key keeps its first position and takes the last value.
    MapLiteral(SourceLocation location, std::vector<std::pair<std::string, std::shared_ptr<Expression>>> values) : Expression(std::move(location)), m_values(std::move(values)) {}
    [[nodiscard]] const std::vector<std::pair<std::string, std::shared_ptr<Expression>>>& getValues() const { return m_values; }

    [[nodiscard]] runtime::ValuePtr evaluate(runtime::Interpreter& interpreter, const runtime::EnvPtr& environment) const override;
    void print(std::ostream& os) const override;

private:
    std::vector<std::pair<std::string, std::shared_ptr<Expression>>> m_values;
};

} // namespace falx::ast
