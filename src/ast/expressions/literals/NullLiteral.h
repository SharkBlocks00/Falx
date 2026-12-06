#pragma once

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../../Expression.h"
#include "../../../tokens/Token.h"

namespace falx::ast {

class NullLiteral final : public Expression {
public:
    explicit NullLiteral(const tokens::Token& token) : Expression(token.getLocation()) {}


    [[nodiscard]] runtime::ValuePtr evaluate(runtime::Interpreter& interpreter, const runtime::EnvPtr& environment) const override;
    void print(std::ostream& os) const override;

};

} // namespace falx::ast
