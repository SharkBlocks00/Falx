#pragma once

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../../Expression.h"
#include "../../../tokens/Token.h"

namespace falx::ast {

class StringLiteral final : public Expression {
public:
    explicit StringLiteral(const tokens::Token& token);

    [[nodiscard]] const std::string& getValue() const {
        return m_value;
    }

    [[nodiscard]] runtime::ValuePtr evaluate(runtime::Interpreter& interpreter, const runtime::EnvPtr& environment) const override;
    void print(std::ostream& os) const override;

private:
    std::string m_value;
};

} // namespace falx::ast
