#pragma once

#include <memory>
#include <vector>

#include "../Expression.h"
#include "../Statement.h"
#include "../expressions/VariableExpression.h"

namespace falx::ast {


class DestructureDeclaration final : public Statement {
public:
    DestructureDeclaration(SourceLocation location, std::vector<std::shared_ptr<VariableExpression>> targets,
                           std::shared_ptr<Expression> initializer, const bool isMutable, const bool exported)
        : Statement(std::move(location)), m_targets(std::move(targets)), m_initializer(std::move(initializer)),
          m_mutable(isMutable), m_exported(exported) {}

    [[nodiscard]] const std::vector<std::shared_ptr<VariableExpression>>& getTargets() const {
        return m_targets;
    }
    [[nodiscard]] const std::shared_ptr<Expression>& getInitializer() const {
        return m_initializer;
    }
    [[nodiscard]] bool isMutable() const {
        return m_mutable;
    }
    [[nodiscard]] bool isExported() const {
        return m_exported;
    }
    [[nodiscard]] bool exported() const {
        return m_exported;
    }

    runtime::ExecResult execute(runtime::Interpreter& interpreter, const runtime::EnvPtr& environment) const override;
    runtime::ExecResult executeTopLevel(runtime::Interpreter& interpreter, const runtime::EnvPtr& environment, const runtime::EnvPtr& exports) const override;
    void print(std::ostream& os) const override;

private:
    std::vector<std::shared_ptr<VariableExpression>> m_targets;
    std::shared_ptr<Expression> m_initializer;
    bool m_mutable;
    bool m_exported;
};

} // namespace falx::ast
