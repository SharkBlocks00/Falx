#include "FalxStruct.h"

#include "../../ast/Expression.h"
#include "../../diagnostics/exceptions/runtime/MethodExceptions.h"
#include "../../diagnostics/exceptions/runtime/PropertyExceptions.h"
#include "../../diagnostics/exceptions/runtime/VariableExceptions.h"
#include "../environment/Environment.h"
#include "../interpreter/Interpreter.h"
#include "../objects/FalxNull.h"
#include "UserFunction.h"

namespace falx::runtime {

using namespace diagnostics;

FalxStruct::FalxStruct(std::shared_ptr<const StructDefinition> definition)
    : m_definition(std::move(definition)), m_environment(Environment::create(m_definition->closure)) {
    for (const ast::FieldDefinition& field : m_definition->fields) {
        m_environment->define(field.getName(), makeNull());
    }
    for (const auto& [name, method] : m_definition->methods) {
        m_methods.emplace(name, std::make_shared<UserFunction>(method->code(), m_environment));
    }
}

ValuePtr FalxStruct::get(const std::string& name) {
    if (const auto it = m_methods.find(name); it != m_methods.end()) { return it->second; }
    try {
        return m_environment->getLocal(name);
    } catch (const UndefinedVariableException&) {
        throw CannotAccessPropertyException(name);
    }
}

void FalxStruct::set(const std::string& name, const ValuePtr& value) {
    try {
        m_environment->assignLocal(name, value);
    } catch (const UndefinedVariableException&) {
        throw CannotSetPropertyException(m_definition->name, name);
    }
}

bool FalxStruct::equalsValue(const ValuePtr& other) const {
    const auto instance = std::dynamic_pointer_cast<const FalxStruct>(other);
    if (!instance || instance->m_definition != m_definition) { return false; }
    for (const ast::FieldDefinition& field : m_definition->fields) {
        if (!m_environment->getLocal(field.getName())->equalsValue(instance->m_environment->getLocal(field.getName()))) {
            return false;
        }
    }
    return true;
}

std::string FalxStruct::asString() const {
    std::string text = m_definition->name + "{";
    bool first = true;
    for (const std::string& name : m_environment->names()) {
        if (!first) { text += ", "; }
        first = false;
        text += "'" + name + "': " + m_environment->getLocal(name)->asString();
    }
    return text + "}";
}

ValuePtr StructConstructor::call(Interpreter& interpreter, ValueList& arguments) {
    const auto& fields = m_definition->fields;
    if (arguments.size() > fields.size()) {
        throw InvalidArgumentCountException(static_cast<int>(arguments.size()), static_cast<int>(fields.size()));
    }

    const auto instance = std::make_shared<FalxStruct>(m_definition);
    for (std::size_t i = 0; i < fields.size(); ++i) {
        ValuePtr value;
        if (i < arguments.size()) {
            value = arguments[i];
        } else if (fields[i].getDefaultValue()) {
            value = fields[i].getDefaultValue()->evaluate(interpreter, Environment::create(m_definition->closure));
        } else {
            value = makeNull();
        }
        instance->set(fields[i].getName(), value);
    }
    return instance;
}

bool StructConstructor::equalsValue(const ValuePtr& other) const {
    const auto constructor = std::dynamic_pointer_cast<const StructConstructor>(other);
    return constructor && constructor->m_definition == m_definition;
}

} // namespace falx::runtime
