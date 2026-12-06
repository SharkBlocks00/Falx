// Type inference for expressions. Mirrors the Python reference implementation (types/ExpressionChecker.py):
// every kind of expression has one `expression_<Name>` method, and each failure raises the specific diagnostic.

#include "ExpressionChecker.hpp"

#include <algorithm>
#include <cctype>
#include <sstream>

#include "../../diagnostics/exceptions/AllExceptions.h"
#include "../../helpers/StringUtils.h"
#include "../builtins/Builtins.h"
#include "../relations/TypeRelations.hpp"

namespace falx::types {

using namespace diagnostics;
using TypePtr = std::shared_ptr<const FalxType>;
using tokens::TokenKind;

namespace {

bool same(const TypePtr& a, const TypePtr& b) { return *a == *b; }

bool oneOf(const TypePtr& type, const std::vector<TypePtr>& candidates) {
    return std::ranges::any_of(candidates, [&](const TypePtr& candidate) { return same(type, candidate); });
}

template <typename Container>
bool hasToken(const Container& container, const TokenKind kind) { return std::ranges::find(container, kind) != container.end(); }

bool hasNull(const TypePtr& type) {
    const auto* union_ = dynamic_cast<const UnionType*>(type.get());
    return union_ != nullptr && std::ranges::any_of(union_->getMembers(), [](const TypePtr& m) { return same(m, NULL_LITERAL); });
}

/// Python's str.capitalize(): first character upper case, the rest lower case.
std::string capitalize(std::string text) {
    for (std::size_t i = 0; i < text.size(); ++i) {
        text[i] = static_cast<char>(i == 0 ? std::toupper(static_cast<unsigned char>(text[i])) : std::tolower(static_cast<unsigned char>(text[i])));
    }
    return text;
}

std::string operatorSymbol(const TokenKind kind) {
    const auto found = OPERATOR_SYMBOLS.find(kind);
    return found != OPERATOR_SYMBOLS.end() ? found->second : std::string(tokens::to_string(kind));
}

} // namespace

// ------------------------------------------------------------------ helpers shared with the statement checker

std::optional<TypePtr> binaryResult(const TokenKind& op, const TypePtr& left, const TypePtr& right) {
    const bool bothNumeric = oneOf(left, NUMERIC) && oneOf(right, NUMERIC);
    const TypePtr numericResult = same(left, FLOAT_LITERAL) || same(right, FLOAT_LITERAL) ? FLOAT_LITERAL : INTEGER_LITERAL;

    if (op == TokenKind::PLUS) {
        if (bothNumeric) { return numericResult; }
        if (oneOf(left, NUMERIC) && same(right, STRING_LITERAL)) { return STRING_LITERAL; }
        if (same(left, STRING_LITERAL) && oneOf(right, {STRING_LITERAL, INTEGER_LITERAL, FLOAT_LITERAL, BOOLEAN_LITERAL})) { return STRING_LITERAL; }
    } else if (op == TokenKind::MINUS || op == TokenKind::SLASH || op == TokenKind::PERCENT) {
        if (bothNumeric) { return numericResult; }
    } else if (op == TokenKind::STAR) {
        if (bothNumeric) { return numericResult; }
        if (oneOf(left, NUMERIC) && same(right, STRING_LITERAL)) { return STRING_LITERAL; }
    } else if (hasToken(COMPARISONS, op)) {
        if (bothNumeric) { return BOOLEAN_LITERAL; }
    }
    return std::nullopt;
}

TypePtr widen(TypePtr type, const bool& mut) {
    // A bare `null` says nothing about what a variable will hold later, so a `let` gets `any`.
    if ((same(type, NEVER) || same(type, NULL_LITERAL)) && mut) { return ANY; }

    if (const auto* array = dynamic_cast<const ArrayType*>(type.get());
        array && (same(array->getElementType(), NEVER) || same(array->getElementType(), NULL_LITERAL))) {
        return std::make_shared<ArrayType>(ANY);
    }
    if (const auto* map = dynamic_cast<const MapType*>(type.get());
        map && (same(map->getValueType(), NEVER) || same(map->getValueType(), NULL_LITERAL))) {
        return std::make_shared<MapType>(map->getKeyType(), ANY);
    }
    return type;
}

TypePtr flowType(TypePtr declared, TypePtr value) {
    if (same(value, ANY) || !isNullable(declared)) { return declared; }
    return isAssignable(declared, value) ? value : declared;
}

// ------------------------------------------------------------------ plumbing

TypePtr ExpressionChecker::infer(const std::shared_ptr<ast::Expression>& expression, std::optional<TypePtr> expected) {
    if (!expression) { throw std::invalid_argument("Expression cannot be null"); }

    if (const auto node = std::dynamic_pointer_cast<ast::NumberLiteral>(expression)) { return expression_NumberLiteral(*node, expected); }
    if (const auto node = std::dynamic_pointer_cast<ast::StringLiteral>(expression)) { return expression_StringLiteral(*node, expected); }
    if (const auto node = std::dynamic_pointer_cast<ast::BooleanLiteral>(expression)) { return expression_BooleanLiteral(*node, expected); }
    if (const auto node = std::dynamic_pointer_cast<ast::NullLiteral>(expression)) { return expression_NullLiteral(*node, expected); }
    if (const auto node = std::dynamic_pointer_cast<ast::ArrayLiteral>(expression)) { return expression_ArrayLiteral(*node, expected); }
    if (const auto node = std::dynamic_pointer_cast<ast::MapLiteral>(expression)) { return expression_MapLiteral(*node, expected); }
    if (const auto node = std::dynamic_pointer_cast<ast::TupleLiteral>(expression)) { return expression_TupleLiteral(*node, expected); }
    if (const auto node = std::dynamic_pointer_cast<ast::VariableExpression>(expression)) { return expression_VariableExpression(*node, expected); }
    if (const auto node = std::dynamic_pointer_cast<ast::AssignmentExpression>(expression)) { return expression_AssignmentExpression(*node, expected); }
    if (const auto node = std::dynamic_pointer_cast<ast::DestructureAssignment>(expression)) { return expression_DestructureAssignmentExpression(*node, expected); }
    if (const auto node = std::dynamic_pointer_cast<ast::BinaryExpression>(expression)) { return expression_BinaryExpression(*node, expected); }
    if (const auto node = std::dynamic_pointer_cast<ast::UnaryExpression>(expression)) { return expression_UnaryExpression(*node, expected); }
    if (const auto node = std::dynamic_pointer_cast<ast::LogicalExpression>(expression)) { return expression_LogicalExpression(*node, expected); }
    if (const auto node = std::dynamic_pointer_cast<ast::NullCoalesceExpression>(expression)) { return expression_NullCoalesceExpression(*node, expected); }
    if (const auto node = std::dynamic_pointer_cast<ast::OptionalChainExpression>(expression)) { return expression_OptionalChainExpression(*node, expected); }
    if (const auto node = std::dynamic_pointer_cast<ast::GetExpression>(expression)) { return expression_GetExpression(*node, expected); }
    if (const auto node = std::dynamic_pointer_cast<ast::SetExpression>(expression)) { return expression_SetExpression(*node, expected); }
    if (const auto node = std::dynamic_pointer_cast<ast::IndexExpression>(expression)) { return expression_IndexExpression(*node, expected); }
    if (const auto node = std::dynamic_pointer_cast<ast::IndexSetExpression>(expression)) { return expression_IndexSetExpression(*node, expected); }
    if (const auto node = std::dynamic_pointer_cast<ast::FunctionCallExpression>(expression)) { return expression_FunctionCallExpression(*node, expected); }

    throw TypeCheckError("Type checking is not implemented for this kind of expression.", expression->getLocation());
}

TypePtr ExpressionChecker::inferValue(const std::shared_ptr<ast::Expression>& expression, std::optional<TypePtr> expected) {
    const TypePtr type = infer(expression, expected);
    if (same(type, VOID)) {
        throw VoidValueException(describe(expression) + " does not return a value", expression->getLocation());
    }
    return type;
}

std::pair<Facts, Facts> ExpressionChecker::factsFor(const std::shared_ptr<ast::Expression>& condition) {
    return conditionFacts(condition, [this](const auto& name) { return m_environment->typeOf(name); });
}

std::string ExpressionChecker::describe(const std::shared_ptr<ast::Expression>& expression) {
    if (const auto* variable = dynamic_cast<const ast::VariableExpression*>(expression.get())) { return "'" + variable->getName() + "'"; }
    if (dynamic_cast<const ast::GetExpression*>(expression.get()) != nullptr) { return "'" + source(expression) + "'"; }
    if (dynamic_cast<const ast::FunctionCallExpression*>(expression.get()) != nullptr) { return "the result of '" + source(expression) + "'"; }
    return "this expression";
}

std::string ExpressionChecker::source(const std::shared_ptr<ast::Expression>& expression) {
    if (const auto* variable = dynamic_cast<const ast::VariableExpression*>(expression.get())) { return variable->getName(); }
    if (const auto* get = dynamic_cast<const ast::GetExpression*>(expression.get())) {
        return source(get->getObject()) + (get->isOptional() ? "?." : ".") + get->getProperty();
    }
    if (const auto* call = dynamic_cast<const ast::FunctionCallExpression*>(expression.get())) { return source(call->getCallee()) + "(...)"; }
    if (const auto* index = dynamic_cast<const ast::IndexExpression*>(expression.get())) { return source(index->getObject()) + "[...]"; }
    if (const auto* chain = dynamic_cast<const ast::OptionalChainExpression*>(expression.get())) { return source(chain->getChain()); }
    return "...";
}

void ExpressionChecker::requireAssignable(const TypePtr& expected, const TypePtr& actual, const std::string& what, const std::optional<ast::SourceLocation>& location) {
    if (isAssignable(expected, actual)) { return; }

    std::string message = "Cannot assign '" + actual->toString() + "' to " + what + " of type '" + expected->toString() + "'";
    if (isNullable(actual) && isAssignable(expected, nonNull(actual))) {
        message += ": the value may be null. Use '?? default' to supply a value, or allow null with '";
        message += dynamic_cast<const UnionType*>(expected.get()) == nullptr ? expected->toString() + "?'" : expected->toString() + " | null'";
    }
    throw TypeMismatchException(message, location);
}

TypePtr ExpressionChecker::nonNullReceiver(const TypePtr& type, const ast::Expression& node, const std::shared_ptr<ast::Expression>& receiver, const std::string& action, const bool& optional) {
    // Removes null from something that is being dereferenced, or complains. `?.` and `?[` allow null and mark the chain.
    if (same(type, ANY) || !isNullable(type)) { return type; }

    if (optional) {
        if (!m_chains.empty()) { m_chains.back() = true; }
        return nonNull(type);
    }
    if (same(type, NULL_LITERAL)) { throw NullableValueException("Cannot " + action + " on null", node.getLocation()); }

    throw NullableValueException(
        capitalize(describe(receiver)) + " may be null ('" + type->toString() + "'), so you cannot " + action + " on it. "
        "Use '?.' to only do so when it is not null, or check it against null first",
        node.getLocation());
}

// ------------------------------------------------------------------ literals

TypePtr ExpressionChecker::expression_NumberLiteral(const ast::NumberLiteral& node, std::optional<TypePtr>) {
    return std::holds_alternative<std::int64_t>(node.getValue()) ? INTEGER_LITERAL : FLOAT_LITERAL;
}
TypePtr ExpressionChecker::expression_StringLiteral(const ast::StringLiteral&, std::optional<TypePtr>) { return STRING_LITERAL; }
TypePtr ExpressionChecker::expression_BooleanLiteral(const ast::BooleanLiteral&, std::optional<TypePtr>) { return BOOLEAN_LITERAL; }
TypePtr ExpressionChecker::expression_NullLiteral(const ast::NullLiteral&, const std::optional<TypePtr>&) { return NULL_LITERAL; }

TypePtr ExpressionChecker::expression_ArrayLiteral(const ast::ArrayLiteral& node, const std::optional<TypePtr>& expected) {
    const auto elementHint = hint<ArrayType>(expected, [](const ArrayType& t) { return t.getElementType(); });

    if (node.getElements().empty()) { return std::make_shared<ArrayType>(elementHint ? *elementHint : ANY); }

    std::vector<TypePtr> elementTypes;
    for (const auto& element : node.getElements()) { elementTypes.push_back(inferValue(element, elementHint)); }

    if (elementHint && std::ranges::all_of(elementTypes, [&](const TypePtr& t) { return isAssignable(*elementHint, t); })) {
        return std::make_shared<ArrayType>(*elementHint);
    }
    return std::make_shared<ArrayType>(makeUnion(elementTypes));
}

TypePtr ExpressionChecker::expression_MapLiteral(const ast::MapLiteral& node, const std::optional<TypePtr>& expected) {
    const auto valueHint = hint<MapType>(expected, [](const MapType& t) { return t.getValueType(); });

    if (node.getValues().empty()) { return std::make_shared<MapType>(STRING_LITERAL, valueHint ? *valueHint : ANY); }

    std::vector<TypePtr> valueTypes;
    for (const auto& entry : node.getValues()) { valueTypes.push_back(inferValue(entry.second, valueHint)); }

    if (valueHint && std::ranges::all_of(valueTypes, [&](const TypePtr& t) { return isAssignable(*valueHint, t); })) {
        return std::make_shared<MapType>(STRING_LITERAL, *valueHint);
    }

    // A map whose values differ is used like a record, so its values are `any`; structs give typed fields.
    const bool allSame = std::ranges::all_of(valueTypes, [&](const TypePtr& t) { return same(t, valueTypes.front()); });
    return std::make_shared<MapType>(STRING_LITERAL, allSame ? valueTypes.front() : ANY);
}

TypePtr ExpressionChecker::expression_TupleLiteral(const ast::TupleLiteral& node, const std::optional<TypePtr>& expected) {
    const std::vector<TypePtr>* hints = nullptr;
    if (expected && *expected) {
        if (const auto* tuple = dynamic_cast<const TupleType*>(expected->get()); tuple && tuple->getElementTypes().size() == node.getElements().size()) {
            hints = &tuple->getElementTypes();
        }
    }

    std::vector<TypePtr> elementTypes;
    for (std::size_t i = 0; i < node.getElements().size(); ++i) {
        std::optional<TypePtr> elementHint;
        if (hints != nullptr) { elementHint = (*hints)[i]; }
        elementTypes.push_back(inferValue(node.getElements()[i], elementHint));
    }
    return std::make_shared<TupleType>(std::move(elementTypes));
}

// ------------------------------------------------------------------ variables and assignment

TypePtr ExpressionChecker::expression_VariableExpression(const ast::VariableExpression& node, std::optional<TypePtr>) const {
    if (const auto type = m_environment->typeOf(node.getName())) { return *type; }
    if (m_environment->isPending(node.getName())) { return ANY; } // declared further down; legal to refer to from inside a function
    throw UndefinedVariableException(node.getName(), node.getLocation());
}

TypePtr ExpressionChecker::expression_AssignmentExpression(const ast::AssignmentExpression& node, std::optional<TypePtr>) {
    const auto symbol = m_environment->lookup(node.getName());

    if (!symbol) {
        if (m_environment->isPending(node.getName())) { return inferValue(node.getValue()); }
        throw UndefinedVariableException(node.getName(), node.getLocation());
    }
    if (!(*symbol)->isMutable()) { throw AssignToConstantException(node.getName(), node.getLocation()); }

    const TypePtr declared = (*symbol)->getType();
    const TypePtr value = inferValue(node.getValue(), declared);
    requireAssignable(declared, value, "variable '" + node.getName() + "'", node.getValue()->getLocation());
    m_environment->narrow(node.getName(), flowType(declared, value));
    return value;
}

TypePtr ExpressionChecker::expression_DestructureAssignmentExpression(const ast::DestructureAssignment& node, std::optional<TypePtr>) {
    const TypePtr value = inferValue(node.getValue());
    const auto elementTypes = unpackTuple(value, static_cast<int>(node.getTargets().size()), node.getLocation());

    for (std::size_t i = 0; i < node.getTargets().size(); ++i) {
        const auto& target = node.getTargets()[i];
        const auto symbol = m_environment->lookup(target->getName());

        if (!symbol) {
            if (m_environment->isPending(target->getName())) { continue; }
            throw UndefinedVariableException(target->getName(), target->getLocation());
        }
        if (!(*symbol)->isMutable()) { throw AssignToConstantException(target->getName(), target->getLocation()); }

        const TypePtr declared = (*symbol)->getType();
        requireAssignable(declared, elementTypes[i], "variable '" + target->getName() + "'", target->getLocation());
        m_environment->narrow(target->getName(), flowType(declared, elementTypes[i]));
    }
    return value;
}

std::vector<TypePtr> ExpressionChecker::unpackTuple(const TypePtr& value, const int& count, const ast::SourceLocation& location) {
    if (same(value, ANY)) { return std::vector<TypePtr>(static_cast<std::size_t>(count), ANY); }

    if (const auto* tuple = dynamic_cast<const TupleType*>(value.get())) {
        if (tuple->getElementTypes().size() != static_cast<std::size_t>(count)) {
            throw DestructureCountException(count, static_cast<std::int64_t>(tuple->getElementTypes().size()), location);
        }
        return tuple->getElementTypes();
    }

    if (isNullable(value) && !same(nonNull(value), NEVER) && dynamic_cast<const TupleType*>(nonNull(value).get()) != nullptr) {
        throw NullableValueException("Cannot destructure '" + value->toString() + "': it may be null", location);
    }
    throw UnexpectedTypeException("tuple", value->toString(), location);
}

// ------------------------------------------------------------------ operators

void ExpressionChecker::operatorError(const TokenKind op, const TypePtr& left, const TypePtr& right, const ast::SourceLocation& location) {
    const std::string l = left->toString();
    const std::string r = right->toString();
    switch (op) {
        case TokenKind::PLUS: throw CannotAddWithValueException(l, r, location);
        case TokenKind::MINUS: throw CannotMinusFromValueException(l, r, location);
        case TokenKind::STAR: throw CannotMultiplyByValueException(r, l, location);
        case TokenKind::SLASH: throw CannotDivideByValueException(r, l, location);
        case TokenKind::PERCENT: throw CannotModWithValueException(l, r, location);
        default:
            // At runtime the right-hand side is the one that fails to convert when the left is a number.
            if (oneOf(left, NUMERIC)) { throw located(CannotConvertToTypeException(r, "float"), location); }
            throw located(CannotCompareToException(l, r), location);
    }
}

void ExpressionChecker::rejectMaybeNull(const TypePtr& type, const std::shared_ptr<ast::Expression>& operand, const TokenKind& op, const ast::SourceLocation& location) {
    if (hasNull(type)) {
        throw NullableValueException(
            capitalize(describe(operand)) + " may be null ('" + type->toString() + "'), so it cannot be used with '" + operatorSymbol(op) +
            "'. Use '?\?' to supply a default first",
            location);
    }
}

TypePtr ExpressionChecker::expression_BinaryExpression(const ast::BinaryExpression& node, std::optional<TypePtr>) {
    const TokenKind op = node.getOperator().getTokenKind();
    const TypePtr left = inferValue(node.getLeft());
    const TypePtr right = inferValue(node.getRight());

    if (hasToken(EQUALITIES, op)) { return BOOLEAN_LITERAL; }

    rejectMaybeNull(left, node.getLeft(), op, node.getLocation());
    rejectMaybeNull(right, node.getRight(), op, node.getLocation());

    std::vector<TypePtr> results;
    for (const auto& leftMember : membersOf(left)) {
        for (const auto& rightMember : membersOf(right)) {
            if (same(leftMember, ANY) || same(rightMember, ANY)) {
                results.push_back(hasToken(COMPARISONS, op) ? BOOLEAN_LITERAL : ANY);
                continue;
            }
            const auto result = binaryResult(op, leftMember, rightMember);
            if (!result) { operatorError(op, leftMember, rightMember, node.getLocation()); }
            results.push_back(*result);
        }
    }
    return makeUnion(results);
}

TypePtr ExpressionChecker::expression_UnaryExpression(const ast::UnaryExpression& node, std::optional<TypePtr>) {
    const TypePtr operand = inferValue(node.getExpression());
    const bool minus = node.getOperator().getTokenKind() == TokenKind::MINUS;

    if (hasNull(operand)) {
        throw NullableValueException(
            capitalize(describe(node.getExpression())) + " may be null ('" + operand->toString() + "'), so it cannot be used with '" + (minus ? "-" : "!") + "'",
            node.getLocation());
    }

    std::vector<TypePtr> results;
    for (const auto& member : membersOf(operand)) {
        if (same(member, ANY)) {
            results.push_back(minus ? ANY : BOOLEAN_LITERAL);
        } else if (minus ? oneOf(member, NUMERIC) : oneOf(member, {BOOLEAN_LITERAL, STRING_LITERAL})) {
            results.push_back(minus ? member : BOOLEAN_LITERAL);
        } else {
            throw CannotInvertValueException(member->toString(), node.getLocation());
        }
    }
    return makeUnion(results);
}

void ExpressionChecker::requireTruthy(const TypePtr& type, const std::shared_ptr<ast::Expression>& operand, const std::string& op, const ast::SourceLocation& location) {
    if (hasNull(type)) {
        throw NullableValueException(
            capitalize(describe(operand)) + " may be null ('" + type->toString() + "'), so it cannot be used as a condition with '" + op + "'", location);
    }
    for (const auto& member : membersOf(type)) {
        if (!oneOf(member, {ANY, BOOLEAN_LITERAL, STRING_LITERAL})) {
            throw located(CannotEvaluateValueException(member->toString(), op), location);
        }
    }
}

TypePtr ExpressionChecker::expression_LogicalExpression(const ast::LogicalExpression& node, std::optional<TypePtr>) {
    const TokenKind op = node.getOperator().getTokenKind();
    const TypePtr left = inferValue(node.getLeft());
    requireTruthy(left, node.getLeft(), operatorSymbol(op), node.getLocation());

    const auto [whenTrue, whenFalse] = factsFor(node.getLeft());
    const TypePtr right = scope([&](TypeEnvironment&) { return inferValue(node.getRight()); }, op == TokenKind::AND ? whenTrue : whenFalse);
    return makeUnion({left, right});
}

TypePtr ExpressionChecker::expression_NullCoalesceExpression(const ast::NullCoalesceExpression& node, std::optional<TypePtr> expected) {
    const TypePtr left = inferValue(node.getLeft(), expected);
    const TypePtr right = inferValue(node.getRight(), expected);
    if (same(left, ANY)) { return ANY; }
    return makeUnion({nonNull(left), right});
}

// ------------------------------------------------------------------ member access

TypePtr ExpressionChecker::expression_OptionalChainExpression(const ast::OptionalChainExpression& node, std::optional<TypePtr> expected) {
    m_chains.push_back(false);
    TypePtr inner;
    try {
        inner = infer(node.getChain(), expected);
    } catch (...) {
        m_chains.pop_back();
        throw;
    }
    const bool shortCircuits = m_chains.back();
    m_chains.pop_back();
    return shortCircuits && !same(inner, VOID) ? makeNullable(inner) : inner;
}

TypePtr ExpressionChecker::expression_GetExpression(const ast::GetExpression& node, std::optional<TypePtr>) {
    TypePtr receiver = inferValue(node.getObject());
    receiver = nonNullReceiver(receiver, node, node.getObject(), "read '" + node.getProperty() + "'", node.isOptional());
    return memberType(receiver, node.getProperty(), node.getObject(), node.getLocation());
}

TypePtr ExpressionChecker::memberType(const TypePtr& receiver, const std::string& name, const std::shared_ptr<ast::Expression>& object, const ast::SourceLocation& location) {
    if (same(receiver, NEVER)) { return NEVER; }
    std::vector<TypePtr> results;
    for (const auto& member : membersOf(receiver)) { results.push_back(_singleMember(member, name, object, location)); }
    return makeUnion(results);
}

TypePtr ExpressionChecker::_singleMember(const TypePtr& receiver, const std::string& name, const std::shared_ptr<ast::Expression>& object, const ast::SourceLocation& location) {
    if (same(receiver, ANY)) { return ANY; }

    std::vector<std::string> candidates;

    if (const auto* structure = dynamic_cast<const StructType*>(receiver.get())) {
        const StructInfo& info = structure->getInfo();
        if (const auto field = info.getFields().find(name); field != info.getFields().end()) { return field->second.getType(); }
        if (const auto method = info.getMethods().find(name); method != info.getMethods().end()) { return std::make_shared<FunctionType>(method->second); }
        for (const auto& entry : info.getFields()) { candidates.push_back(entry.first); }
        for (const auto& entry : info.getMethods()) { candidates.push_back(entry.first); }
    } else if (const auto* module = dynamic_cast<const ModuleType*>(receiver.get())) {
        if (const auto exported = module->getExports().find(name); exported != module->getExports().end()) { return exported->second; }
        for (const auto& entry : module->getExports()) { candidates.push_back(entry.first); }
    } else {
        if (const auto member = builtinMember(receiver, name)) { return *member; }
        // `map.key` reads like a property, so the key is assumed to exist; `map[key]` is nullable.
        if (const auto* map = dynamic_cast<const MapType*>(receiver.get())) { return map->getValueType(); }
        candidates = builtinMemberNames(receiver);
    }

    std::string message = "'" + source(object) + "' (" + receiver->toString() + ") has no property '" + name + "'";
    if (const auto close = util::getCloseMatches(name, candidates, 1); !close.empty()) { message += ", did you mean '" + close.front() + "'?"; }
    throw CannotAccessPropertyException(message, location);
}

TypePtr ExpressionChecker::expression_SetExpression(const ast::SetExpression& node, std::optional<TypePtr>) {
    TypePtr receiver = inferValue(node.getObject());
    receiver = nonNullReceiver(receiver, node, node.getObject(), "set '" + node.getProperty() + "'", false);
    TypePtr value = inferValue(node.getValue());
    const TypePtr target = _settableMember(receiver, node);

    if (node.getOperator()) {
        value = _combineForAssignment(node.getOperator()->getTokenKind(), target, value, node.getLocation());
    }
    requireAssignable(target, value, "property '" + node.getProperty() + "'", node.getValue()->getLocation());
    return value;
}

TypePtr ExpressionChecker::_settableMember(const TypePtr& receiver, const ast::SetExpression& node) {
    std::vector<TypePtr> results;
    for (const auto& member : membersOf(receiver)) {
        if (same(member, ANY)) {
            results.push_back(ANY);
        } else if (const auto* structure = dynamic_cast<const StructType*>(member.get())) {
            const auto field = structure->getInfo().getFields().find(node.getProperty());
            if (field == structure->getInfo().getFields().end()) {
                throw located(CannotSetPropertyException(structure->getInfo().getName(), node.getProperty()), node.getLocation());
            }
            results.push_back(field->second.getType());
        } else if (const auto* map = dynamic_cast<const MapType*>(member.get())) {
            results.push_back(map->getValueType());
        } else if (dynamic_cast<const TupleType*>(member.get()) != nullptr) {
            throw ImmutableValueException("tuple", node.getLocation());
        } else {
            throw located(CannotSetPropertyException(member->toString(), node.getProperty()), node.getLocation());
        }
    }
    return makeUnion(results);
}

TypePtr ExpressionChecker::_combineForAssignment(const TokenKind& op, const TypePtr& current, const TypePtr& value, const ast::SourceLocation& location) {
    std::vector<TypePtr> results;
    for (const auto& leftMember : membersOf(current)) {
        for (const auto& rightMember : membersOf(value)) {
            if (same(leftMember, ANY) || same(rightMember, ANY)) {
                results.push_back(ANY);
                continue;
            }
            const auto result = binaryResult(op, leftMember, rightMember);
            if (!result) { operatorError(op, leftMember, rightMember, location); }
            results.push_back(*result);
        }
    }
    return makeUnion(results);
}

TypePtr ExpressionChecker::expression_IndexExpression(const ast::IndexExpression& node, std::optional<TypePtr>) {
    TypePtr receiver = inferValue(node.getObject());
    receiver = nonNullReceiver(receiver, node, node.getObject(), "index", node.isOptional());
    const TypePtr index = inferValue(node.getIndex());
    if (same(receiver, NEVER)) { return NEVER; }

    std::vector<TypePtr> results;
    for (const auto& member : membersOf(receiver)) { results.push_back(_indexInto(member, index, node)); }
    return makeUnion(results);
}

// Note: the Python reference calls `_index_into` but never defines it (so indexing crashes its checker);
// this is the intended behaviour.
TypePtr ExpressionChecker::_indexInto(const TypePtr& receiver, const TypePtr& index, const ast::IndexExpression& node) {
    if (same(receiver, ANY)) { return ANY; }

    if (const auto* map = dynamic_cast<const MapType*>(receiver.get())) {
        requireAssignable(map->getKeyType(), index, "map key", node.getIndex()->getLocation());
        return makeNullable(map->getValueType());
    }

    const auto* array = dynamic_cast<const ArrayType*>(receiver.get());
    const auto* tuple = dynamic_cast<const TupleType*>(receiver.get());

    if (same(receiver, STRING_LITERAL) || array != nullptr || tuple != nullptr) {
        requireIndex(index, node.getIndex()->getLocation());

        if (same(receiver, STRING_LITERAL)) { return STRING_LITERAL; }
        if (array != nullptr) { return array->getElementType(); }

        // A literal position into a tuple gives that element's exact type.
        if (const auto* number = dynamic_cast<const ast::NumberLiteral*>(node.getIndex().get());
            number != nullptr && std::holds_alternative<std::int64_t>(number->getValue())) {
            const auto position = std::get<std::int64_t>(number->getValue());
            const auto size = static_cast<std::int64_t>(tuple->getElementTypes().size());
            if (-size <= position && position < size) {
                return tuple->getElementTypes().at(static_cast<std::size_t>(position < 0 ? position + size : position));
            }
        }
        return makeUnion(tuple->getElementTypes());
    }
    throw ObjectIsNotIndexableException(receiver->toString(), node.getLocation());
}

void ExpressionChecker::requireIndex(const TypePtr& index, const ast::SourceLocation& location) {
    if (!isAssignable(INTEGER_LITERAL, index)) {
        throw InvalidIndexTypeException("Index must be an int, but got '" + index->toString() + "'", location);
    }
}

TypePtr ExpressionChecker::expression_IndexSetExpression(const ast::IndexSetExpression& node, const std::optional<TypePtr>&) {
    TypePtr receiver = inferValue(node.getObject());
    receiver = nonNullReceiver(receiver, node, node.getObject(), "assign an index", false);
    const TypePtr index = inferValue(node.getIndex());
    TypePtr value = inferValue(node.getValue());

    std::vector<TypePtr> targets;
    for (const auto& member : membersOf(receiver)) {
        if (same(member, ANY)) {
            targets.push_back(ANY);
        } else if (const auto* array = dynamic_cast<const ArrayType*>(member.get())) {
            requireIndex(index, node.getIndex()->getLocation());
            targets.push_back(array->getElementType());
        } else if (const auto* map = dynamic_cast<const MapType*>(member.get())) {
            requireAssignable(map->getKeyType(), index, "map key", node.getIndex()->getLocation());
            targets.push_back(map->getValueType());
        } else if (dynamic_cast<const TupleType*>(member.get()) != nullptr) {
            throw ImmutableValueException("tuple", node.getLocation());
        } else {
            throw located(ObjectIsNotIndexableException(member->toString()), node.getLocation());
        }
    }

    const TypePtr target = makeUnion(targets);

    if (node.getOperator()) {
        const bool isMap = dynamic_cast<const MapType*>(receiver.get()) != nullptr;
        value = _combineForAssignment(node.getOperator()->getTokenKind(), isMap ? makeNullable(target) : target, value, node.getLocation());
    }
    requireAssignable(target, value, "element", node.getValue()->getLocation());
    return value;
}

// ------------------------------------------------------------------ calls

TypePtr ExpressionChecker::expression_FunctionCallExpression(const ast::FunctionCallExpression& node, const std::optional<TypePtr>&) {
    if (const auto module = _requireCall(node)) { return *module; }

    const auto inferArguments = [&] { for (const auto& argument : node.getArguments()) { (void)inferValue(argument); } };

    TypePtr callee = inferValue(node.getCallee());
    if (same(callee, ANY)) {
        inferArguments();
        return ANY;
    }

    callee = nonNullReceiver(callee, node, node.getCallee(), "call it", false);
    if (same(callee, NEVER)) { // e.g. `x?.method()` where x is known to be null: never runs
        inferArguments();
        return NEVER;
    }

    std::vector<FunctionType> signatures;
    for (const auto& member : membersOf(callee)) {
        if (same(member, ANY)) { continue; }
        const auto* function = dynamic_cast<const FunctionType*>(member.get());
        if (function == nullptr) { throw ObjectNotCallableException(member->toString(), node.getLocation()); }
        signatures.push_back(*function);
    }

    if (signatures.empty()) {
        inferArguments();
        return ANY;
    }
    if (signatures.size() > 1) { signatures = {_commonSignature(signatures, node)}; }
    return _checkCall(signatures.front(), node);
}

FunctionType ExpressionChecker::_commonSignature(const std::vector<FunctionType>& signatures, const ast::FunctionCallExpression& node) {
    // Calling a union of functions only works if they take the same parameters.
    const FunctionType& first = signatures.front();
    std::vector<TypePtr> all;
    for (const auto& signature : signatures) { all.push_back(std::make_shared<FunctionType>(signature)); }

    std::vector<TypePtr> returns;
    for (const auto& signature : signatures) {
        const bool sameParameters = signature.getParameterTypes().size() == first.getParameterTypes().size() &&
            std::ranges::equal(signature.getParameterTypes(), first.getParameterTypes(), [](const TypePtr& a, const TypePtr& b) { return same(a, b); });
        if (!sameParameters || signature.getMinArguments() != first.getMinArguments()) {
            throw ObjectNotCallableException(makeUnion(all)->toString(), node.getLocation());
        }
        returns.push_back(signature.getReturnType());
    }
    return FunctionType(first.getParameterTypes(), makeUnion(returns), first.getRequired(), first.getParameterNames());
}

TypePtr ExpressionChecker::_checkCall(const FunctionType& signature, const ast::FunctionCallExpression& node) {
    const std::size_t count = node.getArguments().size();

    if (count < signature.getMinArguments() || count > signature.getMaxArguments()) {
        const std::size_t low = signature.getMinArguments();
        const std::size_t high = signature.getMaxArguments();
        const std::string expected = low == high ? std::to_string(low) : std::to_string(low) + " to " + std::to_string(high);
        throw InvalidArgumentCountException(std::nullopt, std::nullopt,
            "Expected " + expected + " argument" + (expected == "1" ? "" : "s") + ", but got " + std::to_string(count), node.getLocation());
    }

    for (std::size_t position = 0; position < count; ++position) {
        const TypePtr parameter = signature.getParameterTypes()[position];
        const auto& argument = node.getArguments()[position];
        const TypePtr actual = inferValue(argument, parameter);

        const bool named = position < signature.getParameterNames().size() && !signature.getParameterNames()[position].empty();
        const std::string what = named ? "parameter '" + signature.getParameterNames()[position] + "'" : "argument " + std::to_string(position + 1);
        requireAssignable(parameter, actual, what, argument->getLocation());
    }
    return signature.getReturnType();
}

std::optional<TypePtr> ExpressionChecker::_requireCall(const ast::FunctionCallExpression& node) {
    // `require("literal")` is typed by loading the module; any other call to it gives `any`.
    const auto* callee = dynamic_cast<const ast::VariableExpression*>(node.getCallee().get());
    if (callee == nullptr || callee->getName() != "require") { return std::nullopt; }

    const auto symbol = m_environment->lookup("require");
    if (!symbol || (*symbol)->getKind() != "builtin") { return std::nullopt; }

    if (node.getArguments().size() != 1) {
        throw InvalidArgumentCountException(static_cast<std::int64_t>(node.getArguments().size()), 1, std::nullopt, node.getLocation());
    }

    const auto& argument = node.getArguments().front();
    requireAssignable(REQUIRE_FUNCTION->getParameterTypes().front(), inferValue(argument), "argument 1", argument->getLocation());

    if (const auto* literal = dynamic_cast<const ast::StringLiteral*>(argument.get())) {
        return loadModule(literal->getValue(), node.getLocation());
    }
    return ANY;
}

TypePtr ExpressionChecker::loadModule(const std::string&, const ast::SourceLocation&) {
    throw std::logic_error("ExpressionChecker::loadModule must be provided by TypeChecker");
}

} // namespace falx::types
