#pragma once

#include <memory>
#include <string>
#include <vector>

#include "../ParameterDefinition.h"
#include "../Statement.h"
#include "../types/TypeExpression.h"
#include "../../runtime/values/UserFunction.h"

namespace falx::ast {

class FunctionDeclaration final : public Statement {
public:
    FunctionDeclaration(SourceLocation location, std::string name, std::vector<ParameterDefinition> parameters,
                        std::vector<std::shared_ptr<Statement>> body, bool exported = false, TypeExpressionPtr returnType = nullptr);

    [[nodiscard]] const std::string& getName() const { return m_name; }
    [[nodiscard]] const std::vector<ParameterDefinition>& getParameters() const { return m_code->parameters; }
    [[nodiscard]] const std::vector<std::shared_ptr<Statement>>& getBody() const { return m_code->body; }
    [[nodiscard]] bool isExported() const { return m_exported; }
    [[nodiscard]] const TypeExpressionPtr& getReturnType() const { return m_returnType; }

    /// Checks the parameters and builds the function value closing over `environment` (nothing is defined).
    [[nodiscard]] std::shared_ptr<runtime::UserFunction> createFunction(const runtime::EnvPtr& environment) const;

    runtime::ExecResult execute(runtime::Interpreter& interpreter, const runtime::EnvPtr& environment) const override;
    runtime::ExecResult executeTopLevel(runtime::Interpreter& interpreter, const runtime::EnvPtr& environment, const runtime::EnvPtr& exports) const override;
    void print(std::ostream& os) const override;

private:
    std::string m_name;
    std::shared_ptr<const runtime::FunctionCode> m_code;
    bool m_exported;
    TypeExpressionPtr m_returnType;
};

} // namespace falx::ast
