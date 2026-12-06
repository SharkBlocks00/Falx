//
// Created by SharkBlocks00 on 10/31/2026.
// Copyright (c) Sharx All rights reserved.
//

#include "TypeResolver.h"

#include <ranges>
#include <utility>

#include "../../ast/types/expressions/FunctionTypeExpression.h"
#include "../../ast/types/expressions/NullableTypeExpression.h"
#include "../../ast/types/expressions/TupleTypeExpression.h"
#include "../../ast/types/expressions/UnionTypeExpression.h"
#include "../../diagnostics/exceptions/AllExceptions.h"
#include "../../helpers/StringUtils.h"

namespace falx::types {

TypeResolver::TypeResolver(FindStruct findStruct, StructNames structNames, std::vector<std::string> typeVariables)
    : m_findStruct(std::move(findStruct)), m_structNames(std::move(structNames)), m_typeVariables(typeVariables.begin(), typeVariables.end()) {}

std::shared_ptr<const FalxType> TypeResolver::resolve(const ast::TypeExpressionPtr& expression, const bool &allowVoid) {
    const auto resolved = this->_resolve(expression);

    if (*resolved == *VOID && !allowVoid) {
        throw diagnostics::InvalidTypeAnnotationException("'void' can only be used as a function's return type", expression->getLocation());
    }

    return resolved;
}

std::shared_ptr<const FalxType> TypeResolver::_resolve(const ast::TypeExpressionPtr& expression) {
    if (const auto* named = dynamic_cast<const ast::NamedTypeExpression*>(expression.get())) {
        return _resolveNamed(*named, named->getName(), named->getArguments());
    }

    if (const auto* nullable = dynamic_cast<const ast::NullableTypeExpression*>(expression.get())) {
        return makeNullable(_operand(nullable->getInner()));
    }

    if (const auto* array = dynamic_cast<const ast::ArrayTypeExpression*>(expression.get())) {
        return std::make_shared<ArrayType>(_operand(array->getElement()));
    }

    if (const auto* unionExpr = dynamic_cast<const ast::UnionTypeExpression*>(expression.get())) {
        std::vector<std::shared_ptr<const FalxType>> members;

        for (const auto& member : unionExpr->getMembers()) {
            members.push_back(_operand(member));
        }

        return makeUnion(members);
    }

    if (const auto* tupleExpr = dynamic_cast<const ast::TupleTypeExpression*>(expression.get())) {
        std::vector<std::shared_ptr<const FalxType>> elements;

        for (const auto& element : tupleExpr->getElements()) {
            elements.push_back(_operand(element));
        }

        return std::make_shared<TupleType>(elements);
    }

    if (const auto* functionExpr = dynamic_cast<const ast::FunctionTypeExpression*>(expression.get())) {
        std::vector<std::shared_ptr<const FalxType>> parameters;

        for (const auto& param : functionExpr->getParameters()) {
            parameters.push_back(_operand(param));
        }

        return std::make_shared<FunctionType>(parameters, _resolve(functionExpr->getReturnType()));
    }

    throw diagnostics::InvalidTypeAnnotationException("Unsupported type annotation '" + expression->toString() + "'", expression->getLocation());
}

std::shared_ptr<const FalxType> TypeResolver::_operand(const ast::TypeExpressionPtr &expression) {
    return this->resolve(expression);
}

std::shared_ptr<const FalxType> TypeResolver::_resolveNamed(ast::NamedTypeExpression expression, const std::string &name, std::vector<ast::TypeExpressionPtr> arguments) {
    if (GENERIC_TYPES.contains(name)) {
        const auto& [expected, build] = GENERIC_TYPES.at(name);

        if (arguments.size() != static_cast<std::size_t>(expected)) {
            throw diagnostics::InvalidTypeAnnotationException(
                "Type '" + name + "' needs " + std::to_string(expected) + " type arguments, e.g. '" + name + "<String, int>', but got " + std::to_string(arguments.size()),
                expression.getLocation());
        }

        std::vector<std::shared_ptr<const FalxType>> args;

        for (const auto& argument : arguments) {
            args.push_back(_operand(argument));
        }

        return build(args);
    }

    if (!arguments.empty()) {
        throw diagnostics::InvalidTypeAnnotationException("Type '" + name + "' does not take type arguments", expression.getLocation());
    }

    if (this->m_typeVariables.contains(name)) {
        return std::make_shared<TypeVar>(name);
    }

    if (BUILTIN_TYPES.contains(name)) {
        return BUILTIN_TYPES.at(name);
    }

    if (m_findStruct) {
        if (const auto& _struct = m_findStruct(name)) {
            return std::make_shared<StructType>(*_struct);
        }
    }

    std::vector<std::string> candidates;

    for (const auto &title: BUILTIN_TYPES | std::views::keys) {
        candidates.push_back(title);
    }
    for (const auto& title  : GENERIC_TYPES | std::views::keys) {
        candidates.push_back(title);
    }

    if (m_structNames) {
        const auto structNames = m_structNames();
        candidates.insert(candidates.end(), structNames.begin(), structNames.end());
    }

    const auto close = util::getCloseMatches(name, candidates, 1);

    diagnostics::UnknownTypeException exception(name, expression.getLocation());
    if (!close.empty()) { exception.setMessage(exception.getMessage() + ", did you mean '" + close[0] + "'?"); }
    throw exception;
}

} // namespace falx::types
