#pragma once

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../../Expression.h"
#include "../../../tokens/Token.h"
#include "../../../runtime/objects/FalxValue.h"

namespace falx::ast {

class NumberLiteral final : public Expression {
public:
    explicit NumberLiteral(const tokens::Token& token);

    [[nodiscard]] const runtime::Number& getValue() const {
        return m_value;
    }

    [[nodiscard]] runtime::ValuePtr evaluate(runtime::Interpreter& interpreter, const runtime::EnvPtr& environment) const override;
    void print(std::ostream& os) const override;

private:
    runtime::Number m_value;
};

} // namespace falx::ast
