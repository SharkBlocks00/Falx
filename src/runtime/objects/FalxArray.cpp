#include "FalxArray.h"

#include "CycleGuard.h"
#include "../../diagnostics/exceptions/runtime/IndexExceptions.h"
#include "../../diagnostics/exceptions/runtime/OperationExceptions.h"
#include "../methods/Methods.h"
#include "FalxNull.h"
#include "FalxNumber.h"

namespace falx::runtime {

using namespace diagnostics;

namespace {
std::int64_t indexAsInt(const ValuePtr& index) {
    try {
        return index->asInt();
    } catch (const CannotConvertToTypeException& e) {
        throw InvalidIndexTypeException(e.getMessage(), e.getLocation());
    }
}
} // namespace

std::size_t FalxArray::position(std::int64_t index) const {
    const auto size = static_cast<std::int64_t>(m_values.size());

    if (index < -size || index >= size) {
        throw ArrayIndexInvalidException(index, m_values.size());
    }

    return static_cast<std::size_t>(index < 0 ? index + size : index);
}

ValuePtr FalxArray::get(const std::string& name) {
    if (name == "size") {
        return makeNumber(m_values.size());
    }

    if (auto method = bindMethod(arrayMethods(), shared_from_this(), name)) {
        return method;
    }

    return FalxValue::get(name);
}

ValuePtr FalxArray::index(const ValuePtr& index) {
    return m_values[position(indexAsInt(index))];
}

void FalxArray::indexAssign(const ValuePtr& key, const ValuePtr& value) {
    m_values[position(indexAsInt(key))] = value;
}

bool FalxArray::equalsValue(const ValuePtr& other) const {
    const auto array = std::dynamic_pointer_cast<const FalxArray>(other);

    const CycleGuard guard(this, array.get());
    if (guard.seen()) {
        return true;
    }

    if (!array || array->m_values.size() != m_values.size()) {
        return false;
    }
    for (std::size_t i = 0; i < m_values.size(); ++i) {
        if (!m_values[i]->equalsValue(array->m_values[i])) {
            return false;
        }
    }

    return true;
}

std::string FalxArray::repr() const {
    const CycleGuard guard(this);
    if (guard.seen()) {
        return "[...]";
    }

    std::string text = "[";
    for (std::size_t i = 0; i < m_values.size(); ++i) {
        if (i > 0) { text += ","; }
        text += m_values[i]->repr();
    }

    return text + "]";
}

ValuePtr FalxArray::pop() {
    if (m_values.empty()) {
        return makeNull();
    }
    ValuePtr last = m_values.back();
    m_values.pop_back();

    return last;
}

void FalxArray::insert(const std::int64_t index, const ValuePtr& value) {
    const auto size = static_cast<std::int64_t>(m_values.size());
    if (index == size) {
        m_values.push_back(value);
        return;
    }
    m_values.insert(m_values.begin() + static_cast<std::ptrdiff_t>(position(index)), value);
}

ValuePtr FalxArray::remove(const std::int64_t index) {
    const std::size_t at = position(index);

    ValuePtr removed = m_values[at];
    m_values.erase(m_values.begin() + static_cast<std::ptrdiff_t>(at));

    return removed;
}

bool FalxArray::contains(const ValuePtr& value) const {
    for (const ValuePtr& element : m_values) {
        if (element->equalsValue(value)) { return true; }
    }
    return false;
}

ValuePtr makeArray(ValueList values) {
    return std::make_shared<FalxArray>(std::move(values));
}

} // namespace falx::runtime
