#include "FalxValue.h"

#include <functional>

#include "../../diagnostics/exceptions/runtime/IndexExceptions.h"
#include "../../diagnostics/exceptions/runtime/OperationExceptions.h"
#include "../../diagnostics/exceptions/runtime/PropertyExceptions.h"
#include "../../diagnostics/exceptions/runtime/TypingExceptions.h"

namespace falx::runtime {

using namespace diagnostics;

ValuePtr FalxValue::get(const std::string& name) {
    throw CannotAccessPropertyException(getTypeName() + " has no property '" + name + "'");
}

void FalxValue::set(const std::string& name, const ValuePtr&) {
    throw CannotSetPropertyException(getTypeName(), name);
}

ValuePtr FalxValue::index(const ValuePtr&) {
    throw ObjectIsNotIndexableException(getTypeName());
}

void FalxValue::indexAssign(const ValuePtr&, const ValuePtr&) {
    throw ObjectIsNotIndexableException(getTypeName());
}

ValuePtr FalxValue::add(const ValuePtr& other) {
    throw CannotAddWithValueException(getTypeName(), other->asString());
}

ValuePtr FalxValue::minus(const ValuePtr& other) {
    throw CannotMinusFromValueException(getTypeName(), other->asString());
}

ValuePtr FalxValue::multiply(const ValuePtr& other) {
    throw CannotMultiplyByValueException(other->asString(), getTypeName());
}

ValuePtr FalxValue::divide(const ValuePtr& other) {
    throw CannotDivideByValueException(other->asString(), getTypeName());
}

ValuePtr FalxValue::modulo(const ValuePtr& other) {
    throw CannotModWithValueException(getTypeName(), other->asString());
}

int FalxValue::compareTo(const ValuePtr& other) {
    throw CannotCompareToException(getTypeName(), other->asString());
}

bool FalxValue::equalsValue(const ValuePtr& other) const {
    return other.get() == this;
}

std::size_t FalxValue::hash() const {
    return std::hash<const void*>{}(this);
}

std::string FalxValue::asString() const {
    return "<" + getTypeName() + ">";
}

Number FalxValue::asNumber() const {
    throw CannotConvertToTypeException(getTypeName(), "number");
}

std::int64_t FalxValue::asInt() const {
    throw CannotConvertToTypeException(getTypeName(), "int");
}

double FalxValue::asDouble() const {
    throw CannotConvertToTypeException(getTypeName(), "float");
}

bool FalxValue::asBool() const {
    throw CannotConvertToTypeException(getTypeName(), "bool");
}

} // namespace falx::runtime
