#include "Environment.h"

#include "../../diagnostics/exceptions/runtime/VariableExceptions.h"
#include "../objects/FalxValue.h"

namespace falx::runtime {

using namespace diagnostics;

Environment::Environment(EnvPtr parent, const bool isStandardLibrary)
    : m_parent(std::move(parent)),
      m_isStandardLibrary(isStandardLibrary || (m_parent && m_parent->isStandardLibrary())) {}

EnvPtr Environment::create(EnvPtr parent, const bool isStandardLibrary) {
    return std::make_shared<Environment>(std::move(parent), isStandardLibrary);
}

void Environment::define(const std::string& name, const ValuePtr& value, const bool isMutable) {
    if (m_variables.contains(name)) { throw VariableAlreadyExistsException(name); }
    m_variables.emplace(name, Variable{value, isMutable});
    m_order.push_back(name);
}

void Environment::assign(const std::string& name, const ValuePtr& value) {
    for (Environment* scope = this; scope != nullptr; scope = scope->m_parent.get()) {
        if (const auto it = scope->m_variables.find(name); it != scope->m_variables.end()) {
            if (!it->second.isMutable) { throw AssignToConstantException(name); }
            it->second.value = value;
            return;
        }
    }
    throw UndefinedVariableException(name);
}

void Environment::checkAssignable(const std::string& name) const {
    for (const Environment* scope = this; scope != nullptr; scope = scope->m_parent.get()) {
        if (const auto it = scope->m_variables.find(name); it != scope->m_variables.end()) {
            if (!it->second.isMutable) { throw AssignToConstantException(name); }
            return;
        }
    }
    throw UndefinedVariableException(name);
}

void Environment::assignLocal(const std::string& name, const ValuePtr& value) {
    const auto it = m_variables.find(name);
    if (it == m_variables.end()) { throw UndefinedVariableException(name); }
    if (!it->second.isMutable) { throw AssignToConstantException(name); }
    it->second.value = value;
}

ValuePtr Environment::get(const std::string& name) const {
    for (const Environment* scope = this; scope != nullptr; scope = scope->m_parent.get()) {
        if (const auto it = scope->m_variables.find(name); it != scope->m_variables.end()) {
            return it->second.value;
        }
    }
    throw UndefinedVariableException(name);
}

ValuePtr Environment::getLocal(const std::string& name) const {
    const auto it = m_variables.find(name);
    if (it == m_variables.end()) { throw UndefinedVariableException(name); }
    return it->second.value;
}

const Variable* Environment::findLocal(const std::string& name) const {
    const auto it = m_variables.find(name);
    return it == m_variables.end() ? nullptr : &it->second;
}

} // namespace falx::runtime
