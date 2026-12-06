#include "UserFunction.h"

#include <algorithm>

#include "../../ast/Expression.h"
#include "../../diagnostics/exceptions/runtime/MethodExceptions.h"
#include "../environment/Environment.h"
#include "../interpreter/Interpreter.h"
#include "../objects/FalxNull.h"

namespace falx::runtime {

using namespace diagnostics;

UserFunction::UserFunction(std::shared_ptr<const FunctionCode> code, EnvPtr closure)
    : m_code(std::move(code)), m_closure(std::move(closure)), m_isStandardLibrary(m_closure->isStandardLibrary()) {}

ValuePtr UserFunction::call(Interpreter& interpreter, ValueList& arguments) {
    const auto& parameters = m_code->parameters;

    if (arguments.size() > parameters.size()) {
        throw InvalidArgumentCountException(static_cast<int>(arguments.size()), static_cast<int>(parameters.size()));
    }

    const EnvPtr local = Environment::create(m_closure);

    for (std::size_t i = 0; i < parameters.size(); ++i) {
        const ast::ParameterDefinition& parameter = parameters[i];

        if (i < arguments.size()) {
            local->define(parameter.getName(), arguments[i], true);
        } else if (parameter.getDefaultValue()) {
            local->define(parameter.getName(), parameter.getDefaultValue()->evaluate(interpreter, local), true);
        } else {
            const auto required = std::ranges::count_if(parameters, [](const ast::ParameterDefinition& p) { return !p.getDefaultValue(); });
            throw InvalidArgumentCountException(static_cast<int>(arguments.size()), static_cast<int>(required));
        }
    }

    const Interpreter::CallFrame frame{interpreter};

    for (const auto& statement : m_code->body) {
        ExecResult result = statement->execute(interpreter, local);
        if (result.kind == Completion::Return) {
            return std::move(result.value);
        }
    }

    return makeNull();
}

} // namespace falx::runtime
