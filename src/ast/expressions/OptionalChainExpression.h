#pragma once

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../Expression.h"

namespace falx::ast {

class OptionalChainExpression final : public Expression {
public:
    OptionalChainExpression(SourceLocation location, std::shared_ptr<Expression> chain) : Expression(std::move(location)), m_chain(std::move(chain)) {}

    [[nodiscard]] const std::shared_ptr<Expression>& getChain() const {
        return m_chain;
    }

    [[nodiscard]] runtime::ValuePtr evaluate(runtime::Interpreter& interpreter, const runtime::EnvPtr& environment) const override;
    void print(std::ostream& os) const override;

private:
    std::shared_ptr<Expression> m_chain;
};

} // namespace falx::ast
