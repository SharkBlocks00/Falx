#include "FalxExceptionValue.h"

#include "../../diagnostics/exceptions/AllExceptions.h"
#include "FalxNull.h"
#include "FalxString.h"

namespace falx::runtime {

ValuePtr FalxExceptionValue::get(const std::string& name) {
    if (name == "message") {
        return makeString(m_message);
    }
    if (name == "type") {
        return makeString(m_typeName);
    }

    return FalxValue::get(name);
}

void FalxExceptionValue::raise(const ast::SourceLocation& location) const {
    throw diagnostics::ThrownException(m_typeName, m_message, location);
}

} // namespace falx::runtime
