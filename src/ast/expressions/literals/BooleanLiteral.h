#pragma once

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../../Expression.h"
#include "../../../tokens/Token.h"

namespace falx::ast {

class BooleanLiteral final : public Expression {
public:
    explicit BooleanLiteral(const tokens::Token& token);

    [[nodiscard]] bool getValue() const {
        return m_value;
    }

    [[nodiscard]] runtime::ValuePtr evaluate(runtime::Interpreter& interpreter, const runtime::EnvPtr& environment) const override;
    void print(std::ostream& os) const override;

private:
    bool m_value;
};

} // namespace falx::ast
