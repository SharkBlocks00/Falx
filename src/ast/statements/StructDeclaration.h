#pragma once

#include <memory>
#include <string>
#include <vector>

#include "../FieldDefinition.h"
#include "../Statement.h"
#include "FunctionDeclaration.h"

namespace falx::ast {

class StructDeclaration final : public Statement {
public:
    StructDeclaration(SourceLocation location, std::string name, std::vector<FieldDefinition> fields,
                      std::vector<std::shared_ptr<FunctionDeclaration>> methods, const bool exported)
        : Statement(std::move(location)), m_name(std::move(name)), m_fields(std::move(fields)),
          m_methods(std::move(methods)), m_exported(exported) {}

    [[nodiscard]] const std::string& getName() const {
        return m_name;
    }
    [[nodiscard]] const std::vector<FieldDefinition>& getFields() const {
        return m_fields;
    }
    [[nodiscard]] const std::vector<std::shared_ptr<FunctionDeclaration>>& getMethods() const {
        return m_methods;
    }
    [[nodiscard]] bool exported() const {
        return m_exported;
    }
    [[nodiscard]] bool isExported() const {
        return m_exported;
    }

    runtime::ExecResult execute(runtime::Interpreter& interpreter, const runtime::EnvPtr& environment) const override;
    runtime::ExecResult executeTopLevel(runtime::Interpreter& interpreter, const runtime::EnvPtr& environment, const runtime::EnvPtr& exports) const override;
    void print(std::ostream& os) const override;

private:
    std::string m_name;
    std::vector<FieldDefinition> m_fields;
    std::vector<std::shared_ptr<FunctionDeclaration>> m_methods;
    bool m_exported;
};

} // namespace falx::ast
