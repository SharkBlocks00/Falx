#pragma once

#include <memory>
#include <vector>

#include "../../ast/ParameterDefinition.h"
#include "../../ast/Statement.h"
#include "../functions/Callable.h"

namespace falx::runtime {

struct FunctionCode {
    std::vector<ast::ParameterDefinition> parameters;
    std::vector<std::shared_ptr<ast::Statement>> body;
};

class UserFunction final : public Callable {
public:
    UserFunction(std::shared_ptr<const FunctionCode> code, EnvPtr closure);

    [[nodiscard]] bool isStrict() const override {
        return false;
    }
    [[nodiscard]] std::size_t arity() const override { return m_code->parameters.size(); }
    [[nodiscard]] ValuePtr call(Interpreter& interpreter, ValueList& arguments) override;

    [[nodiscard]] std::string getTypeName() const override {
        return "function";
    }
    [[nodiscard]] std::string asString() const override {
        return "<function>";
    }

    [[nodiscard]] const std::shared_ptr<const FunctionCode>& code() const {
        return m_code;
    }
    [[nodiscard]] const EnvPtr& closure() const {
        return m_closure;
    }
    [[nodiscard]] bool isStandardLibrary() const {
        return m_isStandardLibrary;
    }

private:
    std::shared_ptr<const FunctionCode> m_code;
    EnvPtr m_closure;
    bool m_isStandardLibrary;
};

} // namespace falx::runtime
