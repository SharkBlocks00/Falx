#pragma once

#include <memory>
#include <vector>

#include "../Expression.h"
#include "../Statement.h"

namespace falx::ast {

class WhileStatement final : public Statement {
public:
    WhileStatement(SourceLocation location, std::shared_ptr<Expression> condition, std::vector<std::shared_ptr<Statement>> body)
        : Statement(std::move(location)), m_condition(std::move(condition)), m_body(std::move(body)) {}

    [[nodiscard]] const std::shared_ptr<Expression>& getCondition() const {
        return m_condition;
    }
    [[nodiscard]] const std::vector<std::shared_ptr<Statement>>& getBody() const {
        return m_body;
    }

    runtime::ExecResult execute(runtime::Interpreter& interpreter, const runtime::EnvPtr& environment) const override;
    void print(std::ostream& os) const override;

private:
    std::shared_ptr<Expression> m_condition;
    std::vector<std::shared_ptr<Statement>> m_body;
};

} // namespace falx::ast
