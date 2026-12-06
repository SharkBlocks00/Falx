#pragma once

#include <memory>
#include <string>

#include "../Expression.h"
#include "../Statement.h"
#include "../types/TypeExpression.h"

namespace falx::ast {

class VariableDeclaration final : public Statement {
public:
    VariableDeclaration(SourceLocation location, std::string name, std::shared_ptr<Expression> initializer,
                        const bool isMutable, const bool exported, TypeExpressionPtr typeAnnotation = nullptr)
        : Statement(std::move(location)), m_name(std::move(name)), m_initializer(std::move(initializer)),
          m_mutable(isMutable), m_exported(exported), m_typeAnnotation(std::move(typeAnnotation)) {}

    [[nodiscard]] const std::string& getName() const {
        return m_name;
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
    [[nodiscard]] const TypeExpressionPtr& getTypeAnnotation() const {
        return m_typeAnnotation;
    }

    runtime::ExecResult execute(runtime::Interpreter& interpreter, const runtime::EnvPtr& environment) const override;
    runtime::ExecResult executeTopLevel(runtime::Interpreter& interpreter, const runtime::EnvPtr& environment, const runtime::EnvPtr& exports) const override;
    void print(std::ostream& os) const override;

private:
    std::string m_name;
    std::shared_ptr<Expression> m_initializer;
    bool m_mutable;
    bool m_exported;
    TypeExpressionPtr m_typeAnnotation;
};

} // namespace falx::ast
