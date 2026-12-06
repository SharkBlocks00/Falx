#include "FalxModule.h"

#include "../../diagnostics/exceptions/AllExceptions.h"
#include "../environment/Environment.h"

namespace falx::runtime {

ValuePtr FalxModule::get(const std::string& name) {
    const Variable* variable = m_environment->findLocal(name);
    if (variable == nullptr) {
        throw diagnostics::CannotAccessPropertyException("Module '" + m_name + "' has no property '" + name + "'");
    }
    return variable->value;
}

bool FalxModule::equalsValue(const ValuePtr& other) const {
    const auto module = std::dynamic_pointer_cast<FalxModule>(other);
    return module && module->m_name == m_name && module->m_environment == m_environment;
}

} // namespace falx::runtime
