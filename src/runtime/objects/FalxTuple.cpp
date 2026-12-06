#include "FalxTuple.h"

#include "../../diagnostics/exceptions/runtime/IndexExceptions.h"
#include "../../diagnostics/exceptions/runtime/OperationExceptions.h"
#include "../../diagnostics/exceptions/runtime/TypingExceptions.h"
#include "FalxNumber.h"

namespace falx::runtime {

using namespace diagnostics;

ValuePtr FalxTuple::get(const std::string& name) {
    if (name == "size") {
        return makeNumber(m_values.size());
    }
    return FalxValue::get(name);
}

ValuePtr FalxTuple::index(const ValuePtr& index) {
    std::int64_t requested = 0;

    try {
        requested = index->asInt();
    } catch (const CannotConvertToTypeException& e) {
        throw InvalidIndexTypeException(e.getMessage(), e.getLocation());
    }

    const auto size = static_cast<std::int64_t>(m_values.size());
    if (requested < -size || requested >= size) {
        throw ArrayIndexInvalidException(requested, m_values.size());
    }

    return m_values[static_cast<std::size_t>(requested < 0 ? requested + size : requested)];
}

void FalxTuple::indexAssign(const ValuePtr&, const ValuePtr&) {
    throw ImmutableValueException(getTypeName());
}
void FalxTuple::set(const std::string&, const ValuePtr&) {
    throw ImmutableValueException(getTypeName());
}

bool FalxTuple::equalsValue(const ValuePtr& other) const {
    const auto tuple = std::dynamic_pointer_cast<const FalxTuple>(other);
    if (!tuple || tuple->m_values.size() != m_values.size()) {
        return false;
    }

    for (std::size_t i = 0; i < m_values.size(); ++i) {
        if (!m_values[i]->equalsValue(tuple->m_values[i])) {
            return false;
        }
    }

    return true;
}

bool FalxTuple::isHashable() const {
    for (const ValuePtr& value : m_values) {
        if (!value->isHashable()) { return false; }
    }

    return true;
}

std::size_t FalxTuple::hash() const {
    std::size_t seed = m_values.size();

    for (const ValuePtr& value : m_values) {
        seed ^= value->hash() + 0x9e3779b97f4a7c15ULL + (seed << 6) + (seed >> 2);
    }

    return seed;
}

std::string FalxTuple::repr() const {
    if (m_values.empty()) {
        return "(,,)";
    }
    if (m_values.size() == 1) {
        return "(" + m_values.front()->repr() + ",)";
    }

    std::string text = "(";

    for (std::size_t i = 0; i < m_values.size(); ++i) {
        if (i > 0) { text += ", "; }
        text += m_values[i]->repr();
    }

    return text + ")";
}

ValuePtr makeTuple(ValueList values) {
    return std::make_shared<FalxTuple>(std::move(values));
}

} // namespace falx::runtime
