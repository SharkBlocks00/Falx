// Evaluation and printing of the non-literal expression nodes.

#include <cmath>
#include <ostream>
#include <sstream>

#include "../../diagnostics/exceptions/AllExceptions.h"
#include "../../runtime/environment/Environment.h"
#include "../../runtime/functions/Callable.h"
#include "../../runtime/interpreter/Interpreter.h"
#include "../../runtime/objects/FalxArray.h"
#include "../../runtime/objects/FalxBoolean.h"
#include "../../runtime/objects/FalxNull.h"
#include "../../runtime/objects/FalxNumber.h"
#include "../../runtime/objects/FalxTuple.h"
#include "../../runtime/objects/ShortCircuit.h"
#include "../../runtime/values/UserFunction.h"
#include "AssignmentExpression.h"
#include "BinaryExpression.h"
#include "DestructureAssignment.h"
#include "FunctionCallExpression.h"
#include "GetExpression.h"
#include "IndexExpression.h"
#include "IndexSetExpression.h"
#include "LogicalExpression.h"
#include "NullCoalesceExpression.h"
#include "OptionalChainExpression.h"
#include "SetExpression.h"
#include "UnaryExpression.h"
#include "VariableExpression.h"

namespace falx::ast {

using namespace diagnostics;
using runtime::EnvPtr;
using runtime::Interpreter;
using runtime::ValuePtr;

namespace {

std::string describe(const Expression& expression) {
    std::ostringstream stream;
    expression.print(stream);
    return stream.str();
}

bool isNull(const ValuePtr& value) {
    return std::dynamic_pointer_cast<runtime::FalxNull>(value) != nullptr;
}

} // namespace

// --- VariableExpression ---

ValuePtr VariableExpression::evaluate(Interpreter&, const EnvPtr& environment) const {
    return withLocationOnError(getLocation(), [&] { return environment->get(m_name); });
}

void VariableExpression::print(std::ostream& os) const { os << m_name; }

// --- AssignmentExpression ---

ValuePtr AssignmentExpression::evaluate(Interpreter& interpreter, const EnvPtr& environment) const {
    ValuePtr value = m_value->evaluate(interpreter, environment);
    withLocationOnError(getLocation(), [&] { environment->assign(m_name, value); });
    return value;
}

void AssignmentExpression::print(std::ostream& os) const { os << m_name << " = " << *m_value; }

// --- BinaryExpression ---

ValuePtr BinaryExpression::applyOperator(const tokens::TokenKind operatorKind, const ValuePtr& leftValue, const ValuePtr& rightValue) {
    using tokens::TokenKind;
    switch (operatorKind) {
        case TokenKind::PLUS: return leftValue->add(rightValue);
        case TokenKind::MINUS: return leftValue->minus(rightValue);
        case TokenKind::STAR: return leftValue->multiply(rightValue);
        case TokenKind::SLASH: return leftValue->divide(rightValue);
        case TokenKind::PERCENT: return leftValue->modulo(rightValue);
        case TokenKind::GREATER: return runtime::makeBoolean(leftValue->compareTo(rightValue) > 0);
        case TokenKind::GREATER_EQUAL: return runtime::makeBoolean(leftValue->compareTo(rightValue) >= 0);
        case TokenKind::LESS: return runtime::makeBoolean(leftValue->compareTo(rightValue) < 0);
        case TokenKind::LESS_EQUAL: return runtime::makeBoolean(leftValue->compareTo(rightValue) <= 0);
        case TokenKind::EQUAL_EQUAL: return runtime::makeBoolean(leftValue->equalsValue(rightValue));
        case TokenKind::BANG_EQUAL: return runtime::makeBoolean(!leftValue->equalsValue(rightValue));
        default: throw CannotEvaluateValueException(leftValue->asString(), rightValue->asString());
    }
}

ValuePtr BinaryExpression::evaluate(Interpreter& interpreter, const EnvPtr& environment) const {
    const ValuePtr left = m_left->evaluate(interpreter, environment);
    const ValuePtr right = m_right->evaluate(interpreter, environment);
    const SourceLocation& location = getLocation();

    // The value classes report operand *types*; here the actual operands are known, so the
    // message is rebuilt with them and the location of this expression.
    try {
        return applyOperator(m_operator.getTokenKind(), left, right);
    } catch (const CannotMultiplyByValueException&) {
        throw CannotMultiplyByValueException(right->asString(), left->asString(), location);
    } catch (const CannotDivideByValueException&) {
        throw CannotDivideByValueException(right->asString(), left->asString(), location);
    } catch (const CannotAddWithValueException&) {
        throw CannotAddWithValueException(left->asString(), right->asString(), location);
    } catch (const CannotModWithValueException&) {
        throw CannotModWithValueException(left->asString(), right->asString(), location);
    } catch (const CannotEvaluateValueException&) {
        throw CannotEvaluateValueException(left->asString(), right->asString(), location);
    } catch (const CannotMinusFromValueException&) {
        throw CannotMinusFromValueException(left->asString(), right->asString(), location);
    } catch (FalxException& e) { // comparison, division by zero, failed conversions
        e.withLocation(location);
        throw;
    }
}

void BinaryExpression::print(std::ostream& os) const {
    os << *m_left << ' ' << tokens::to_string(m_operator.getTokenKind()) << ' ' << *m_right;
}

// --- LogicalExpression ---

ValuePtr LogicalExpression::evaluate(Interpreter& interpreter, const EnvPtr& environment) const {
    const ValuePtr left = m_left->evaluate(interpreter, environment);
    try {
        const bool truthy = left->asBool();
        if (m_operator.getTokenKind() == tokens::TokenKind::OR && truthy) { return left; }
        if (m_operator.getTokenKind() == tokens::TokenKind::AND && !truthy) { return left; }
    } catch (const CannotConvertToTypeException&) {
        throw located(CannotEvaluateValueException(left->asString(), std::string(tokens::to_string(m_operator.getTokenKind()))), getLocation());
    }
    return m_right->evaluate(interpreter, environment);
}

void LogicalExpression::print(std::ostream& os) const {
    os << *m_left << ' ' << tokens::to_string(m_operator.getTokenKind()) << ' ' << *m_right;
}

// --- UnaryExpression ---

ValuePtr UnaryExpression::evaluate(Interpreter& interpreter, const EnvPtr& environment) const {
    const ValuePtr value = m_expression->evaluate(interpreter, environment);
    try {
        switch (m_operator.getTokenKind()) {
            case tokens::TokenKind::MINUS: {
                const runtime::Number number = value->asNumber();
                if (const auto* integer = std::get_if<std::int64_t>(&number)) {
                    if (*integer == INT64_MIN) { return runtime::makeNumber(-static_cast<double>(*integer)); }
                    return runtime::makeNumber(-*integer);
                }
                return runtime::makeNumber(-std::get<double>(number));
            }
            case tokens::TokenKind::BANG: return runtime::makeBoolean(!value->asBool());
            default: return value;
        }
    } catch (const CannotConvertToTypeException&) {
        throw CannotInvertValueException(value->asString(), getLocation());
    }
}

void UnaryExpression::print(std::ostream& os) const {
    os << m_operator.getLexeme() << *m_expression;
}

// --- NullCoalesceExpression / OptionalChainExpression ---

ValuePtr NullCoalesceExpression::evaluate(Interpreter& interpreter, const EnvPtr& environment) const {
    ValuePtr value = m_left->evaluate(interpreter, environment);
    if (!isNull(value)) { return value; }
    return m_right->evaluate(interpreter, environment);
}

void NullCoalesceExpression::print(std::ostream& os) const { os << *m_left << " ?? " << *m_right; }

ValuePtr OptionalChainExpression::evaluate(Interpreter& interpreter, const EnvPtr& environment) const {
    ValuePtr value = m_chain->evaluate(interpreter, environment);
    return runtime::isNullShortCircuit(value) ? runtime::makeNull() : value;
}

void OptionalChainExpression::print(std::ostream& os) const { os << *m_chain; }

// --- GetExpression ---

ValuePtr GetExpression::evaluate(Interpreter& interpreter, const EnvPtr& environment) const {
    const ValuePtr value = m_object->evaluate(interpreter, environment);
    if (runtime::isNullShortCircuit(value)) { return value; }
    if (m_optional && isNull(value)) { return runtime::nullShortCircuit(); }

    try {
        return value->get(m_property);
    } catch (const CannotAccessPropertyException&) {
        throw CannotAccessPropertyException("'" + describe(*m_object) + "' has no property '" + m_property + "'", getLocation());
    } catch (FalxException& e) {
        e.withLocation(getLocation());
        throw;
    }
}

void GetExpression::print(std::ostream& os) const { os << *m_object << (m_optional ? "?." : ".") << m_property; }

// --- IndexExpression ---

ValuePtr IndexExpression::evaluate(Interpreter& interpreter, const EnvPtr& environment) const {
    const ValuePtr object = m_object->evaluate(interpreter, environment);
    if (runtime::isNullShortCircuit(object)) { return object; }
    if (m_optional && isNull(object)) { return runtime::nullShortCircuit(); }

    const ValuePtr index = m_index->evaluate(interpreter, environment);
    return withLocationOnError(getLocation(), [&] { return object->index(index); });
}

void IndexExpression::print(std::ostream& os) const { os << *m_object << (m_optional ? "?[" : "[") << *m_index << ']'; }

// --- SetExpression ---

ValuePtr SetExpression::evaluate(Interpreter& interpreter, const EnvPtr& environment) const {
    return withLocationOnError(getLocation(), [&]() -> ValuePtr {
        const ValuePtr object = m_object->evaluate(interpreter, environment);
        ValuePtr value;
        if (m_operator) {
            const ValuePtr current = object->get(m_property);
            const ValuePtr rhs = m_value->evaluate(interpreter, environment);
            value = BinaryExpression::applyOperator(m_operator->getTokenKind(), current, rhs);
        } else {
            value = m_value->evaluate(interpreter, environment);
        }
        object->set(m_property, value);
        return value;
    });
}

void SetExpression::print(std::ostream& os) const { os << *m_object << '.' << m_property << " = " << *m_value; }

// --- IndexSetExpression ---

ValuePtr IndexSetExpression::evaluate(Interpreter& interpreter, const EnvPtr& environment) const {
    const ValuePtr object = m_object->evaluate(interpreter, environment);
    const ValuePtr index = m_index->evaluate(interpreter, environment);
    return withLocationOnError(getLocation(), [&]() -> ValuePtr {
        ValuePtr value;
        if (m_operator) {
            const ValuePtr current = object->index(index);
            const ValuePtr rhs = m_value->evaluate(interpreter, environment);
            value = BinaryExpression::applyOperator(m_operator->getTokenKind(), current, rhs);
        } else {
            value = m_value->evaluate(interpreter, environment);
        }
        object->indexAssign(index, value);
        return value;
    });
}

void IndexSetExpression::print(std::ostream& os) const { os << *m_object << '[' << *m_index << "] = " << *m_value; }

// --- FunctionCallExpression ---

ValuePtr FunctionCallExpression::evaluate(Interpreter& interpreter, const EnvPtr& environment) const {
    const ValuePtr target = m_callee->evaluate(interpreter, environment);
    if (runtime::isNullShortCircuit(target)) { return target; }

    const auto callable = std::dynamic_pointer_cast<runtime::Callable>(target);
    if (!callable) { throw ObjectNotCallableException(target->getTypeName(), getLocation()); }

    runtime::ValueList arguments;
    arguments.reserve(m_arguments.size());
    for (const auto& argument : m_arguments) { arguments.push_back(argument->evaluate(interpreter, environment)); }

    if (arguments.size() != callable->arity() && callable->isStrict()) {
        throw InvalidArgumentCountException(static_cast<std::int64_t>(arguments.size()), static_cast<std::int64_t>(callable->arity()), std::nullopt, getLocation());
    }

    try {
        return callable->call(interpreter, arguments);
    } catch (FalxException& e) {
        const auto* user = dynamic_cast<const runtime::UserFunction*>(callable.get());
        if (user != nullptr && user->isStandardLibrary()) {
            e.relocate(getLocation()); // blame the call in user code, not the library internals
        } else {
            e.withLocation(getLocation());
        }
        throw;
    }
}

void FunctionCallExpression::print(std::ostream& os) const {
    os << *m_callee << '(';
    for (std::size_t i = 0; i < m_arguments.size(); ++i) {
        if (i > 0) { os << ", "; }
        os << *m_arguments[i];
    }
    os << ')';
}

// --- DestructureAssignment ---

const runtime::ValueList& DestructureAssignment::unpack(const ValuePtr& value, const std::size_t count, const SourceLocation& location) {
    const auto tuple = std::dynamic_pointer_cast<runtime::FalxTuple>(value);
    if (!tuple) { throw UnexpectedTypeException("tuple", value->getTypeName(), location); }
    if (tuple->values().size() != count) {
        throw DestructureCountException(static_cast<std::int64_t>(count), static_cast<std::int64_t>(tuple->values().size()), location);
    }
    return tuple->values();
}

ValuePtr DestructureAssignment::evaluate(Interpreter& interpreter, const EnvPtr& environment) const {
    const ValuePtr value = m_value->evaluate(interpreter, environment);
    const runtime::ValueList& elements = unpack(value, m_targets.size(), getLocation());

    for (const auto& target : m_targets) {
        withLocationOnError(target->getLocation(), [&] { environment->checkAssignable(target->getName()); });
    }
    for (std::size_t i = 0; i < m_targets.size(); ++i) { environment->assign(m_targets[i]->getName(), elements[i]); }
    return value;
}

void DestructureAssignment::print(std::ostream& os) const {
    os << '(';
    for (std::size_t i = 0; i < m_targets.size(); ++i) {
        if (i > 0) { os << ", "; }
        os << m_targets[i]->getName();
    }
    os << ") = " << *m_value;
}

} // namespace falx::ast
