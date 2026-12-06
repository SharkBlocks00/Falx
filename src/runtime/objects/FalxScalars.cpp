#include "FalxBoolean.h"
#include "FalxNull.h"

namespace falx::runtime {

bool FalxNull::equalsValue(const ValuePtr& other) const {
    return std::dynamic_pointer_cast<const FalxNull>(other) != nullptr;
}

bool FalxBoolean::equalsValue(const ValuePtr& other) const {
    const auto boolean = std::dynamic_pointer_cast<const FalxBoolean>(other);
    return boolean && boolean->m_value == m_value;
}

ValuePtr makeNull() {
    return std::make_shared<FalxNull>();
}
ValuePtr makeBoolean(const bool value) {
    return std::make_shared<FalxBoolean>(value);
}

} // namespace falx::runtime
