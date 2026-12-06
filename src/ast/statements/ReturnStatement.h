#pragma once

#include <memory>

#include "../Expression.h"
#include "../Statement.h"

namespace falx::ast {

/// `return` or `return value`. `value` is null for a bare return.
class ReturnStatement final : public Statement {
public:
    ReturnStatement(SourceLocation location, std::shared_ptr<Expression> value)
        : Statement(std::move(location)), m_value(std::move(value)) {}

    [[nodiscard]] const std::shared_ptr<Expression>& getValue() const { return m_value; }

    runtime::ExecResult execute(runtime::Interpreter& interpreter, const runtime::EnvPtr& environment) const override;
    void print(std::ostream& os) const override;

private:
    std::shared_ptr<Expression> m_value;
};

} // namespace falx::ast
