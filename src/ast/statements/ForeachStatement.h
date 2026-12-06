#pragma once

#include <memory>
#include <string>
#include <vector>

#include "../Expression.h"
#include "../Statement.h"

namespace falx::ast {

class ForeachStatement final : public Statement {
public:
    ForeachStatement(SourceLocation location, std::string variable, std::shared_ptr<Expression> iterable, std::vector<std::shared_ptr<Statement>> body)
        : Statement(std::move(location)), m_variable(std::move(variable)), m_iterable(std::move(iterable)), m_body(std::move(body)) {}

    [[nodiscard]] const std::string& getVariable() const {
        return m_variable;
    }
    [[nodiscard]] const std::shared_ptr<Expression>& getIterable() const {
        return m_iterable;
    }
    [[nodiscard]] const std::vector<std::shared_ptr<Statement>>& getBody() const {
        return m_body;
    }

    runtime::ExecResult execute(runtime::Interpreter& interpreter, const runtime::EnvPtr& environment) const override;
    void print(std::ostream& os) const override;

private:
    std::string m_variable;
    std::shared_ptr<Expression> m_iterable;
    std::vector<std::shared_ptr<Statement>> m_body;
};

} // namespace falx::ast
