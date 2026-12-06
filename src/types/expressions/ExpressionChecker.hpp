//
// Created by SharkBlocks00 on 11/7/2026.
// Copyright (c) Sharx All rights reserved.
//

#pragma once

#include <array>
#include <functional>
#include <map>
#include "../narrowing/Narrowing.hpp"
#include "../../ast/Expression.h"
#include "../../ast/expressions/AssignmentExpression.h"
#include "../../ast/expressions/DestructureAssignment.h"
#include "../../ast/expressions/FunctionCallExpression.h"
#include "../../ast/expressions/GetExpression.h"
#include "../../ast/expressions/IndexExpression.h"
#include "../../ast/expressions/IndexSetExpression.h"
#include "../../ast/expressions/LogicalExpression.h"
#include "../../ast/expressions/NullCoalesceExpression.h"
#include "../../ast/expressions/OptionalChainExpression.h"
#include "../../ast/expressions/SetExpression.h"
#include "../../ast/expressions/UnaryExpression.h"
#include "../../ast/expressions/VariableExpression.h"
#include "../../ast/expressions/literals/ArrayLiteral.h"
#include "../../ast/expressions/literals/BooleanLiteral.h"
#include "../../ast/expressions/literals/MapLiteral.h"
#include "../../ast/expressions/literals/NullLiteral.h"
#include "../../ast/expressions/literals/NumberLiteral.h"
#include "../../ast/expressions/literals/StringLiteral.h"
#include "../../ast/expressions/literals/TupleLiteral.h"
#include "../../tokens/TokenKind.h"
#include "../environment/TypeEnvironment.h"
#include "../falxtype/FalxType.h"

namespace falx::types {

const std::vector NUMERIC = {INTEGER_LITERAL, FLOAT_LITERAL};
constexpr std::array COMPARISONS = {tokens::TokenKind::GREATER, tokens::TokenKind::GREATER_EQUAL, tokens::TokenKind::LESS, tokens::TokenKind::LESS_EQUAL};
constexpr std::array EQUALITIES = {tokens::TokenKind::EQUAL_EQUAL, tokens::TokenKind::BANG_EQUAL};
const std::map<tokens::TokenKind, std::string> OPERATOR_SYMBOLS = {
    {tokens::TokenKind::PLUS, "+"},
    {tokens::TokenKind::MINUS, "-"},
    {tokens::TokenKind::STAR, "*"},
    {tokens::TokenKind::SLASH, "/"},
    {tokens::TokenKind::PERCENT, "%"},
    {tokens::TokenKind::GREATER, ">"},
    {tokens::TokenKind::GREATER_EQUAL, ">="},
    {tokens::TokenKind::LESS, "<"},
    {tokens::TokenKind::LESS_EQUAL, "<="},
    {tokens::TokenKind::AND, "&&"},
    {tokens::TokenKind::OR, "||"},
};

std::optional<std::shared_ptr<const FalxType>> binaryResult(const tokens::TokenKind& op, const std::shared_ptr<const FalxType>& left, const std::shared_ptr<const FalxType>& right);
std::shared_ptr<const FalxType> widen(std::shared_ptr<const FalxType> type, const bool& mut = true);
std::shared_ptr<const FalxType> flowType(std::shared_ptr<const FalxType> declared, std::shared_ptr<const FalxType> value);

class ExpressionChecker {
protected:
    std::shared_ptr<TypeEnvironment> m_environment{std::make_shared<TypeEnvironment>()};
    std::vector<bool> m_chains;

private:

    static std::string source(const std::shared_ptr<ast::Expression>& expression);

    template<typename T, typename Part>
    std::optional<std::shared_ptr<const FalxType>> hint(
        const std::optional<std::shared_ptr<const FalxType>>& expected,
        Part&& part
    ) const {
        if (!expected || !*expected) {
            return std::nullopt;
        }

        for (const auto& member : membersOf(*expected)) {
            if (const auto typed = std::dynamic_pointer_cast<const T>(member)) {
                return std::invoke(std::forward<Part>(part), *typed);
            }
        }

        return std::nullopt;
    }

    static std::shared_ptr<const FalxType> _singleMember(const std::shared_ptr<const FalxType>& receiver, const std::string& name, const std::shared_ptr<ast::Expression>& object, const ast::SourceLocation& location);
    static std::shared_ptr<const FalxType> _settableMember(const std::shared_ptr<const FalxType>& receiver, const ast::SetExpression& node);
    static std::shared_ptr<const FalxType> _combineForAssignment(const tokens::TokenKind& _operator, const std::shared_ptr<const FalxType>& current, const std::shared_ptr<const FalxType>& value, const ast::SourceLocation& location);

    static std::shared_ptr<const FalxType> _indexInto(const std::shared_ptr<const FalxType>& receiver, const std::shared_ptr<const FalxType>& index, const ast::IndexExpression& node);

    static FunctionType _commonSignature(const std::vector<FunctionType>& signatures, const ast::FunctionCallExpression& node);

    [[nodiscard]] std::shared_ptr<const FalxType> _checkCall(const FunctionType& signature, const ast::FunctionCallExpression& node);
    [[nodiscard]] std::optional<std::shared_ptr<const FalxType>> _requireCall(const ast::FunctionCallExpression& node);

    virtual std::shared_ptr<const FalxType> loadModule(const std::string& name, const ast::SourceLocation& location);
public:
    virtual ~ExpressionChecker() = default;

    [[nodiscard]] std::shared_ptr<const FalxType> infer(const std::shared_ptr<ast::Expression>& expression, std::optional<std::shared_ptr<const FalxType>> expected = std::nullopt);
    [[nodiscard]] std::shared_ptr<const FalxType> inferValue(const std::shared_ptr<ast::Expression>& expression, std::optional<std::shared_ptr<const FalxType>> expected = std::nullopt);

    template<typename Callback>
    auto scope(Callback&& callback, const std::optional<Facts>& facts = std::nullopt, bool functionBoundary = false)
        -> std::invoke_result_t<Callback, TypeEnvironment&> {
        using Result = std::invoke_result_t<Callback, TypeEnvironment&>;
        static_assert(!std::is_reference_v<Result>, "Scope callbacks must not return references.");

        auto previous = m_environment;
        try {
            m_environment = std::make_shared<TypeEnvironment>(previous, functionBoundary);
            if (facts.has_value()) {
                m_environment->narrowAll(*facts);
            }
            if constexpr (std::is_void_v<Result>) {
                std::invoke(std::forward<Callback>(callback), *m_environment);
                m_environment = std::move(previous);
            } else {
                Result result = std::invoke(std::forward<Callback>(callback), *m_environment);
                m_environment = std::move(previous);
                return result;
            }
        } catch (...) {
            m_environment = std::move(previous);
            throw;
        }
    }

    template<typename Callback>
    auto scope(std::shared_ptr<TypeEnvironment> environment, Callback&& callback)
        -> std::invoke_result_t<Callback, TypeEnvironment&> {
        using Result = std::invoke_result_t<Callback, TypeEnvironment&>;
        static_assert(!std::is_reference_v<Result>, "Scope callbacks must not return references.");

        auto previous = m_environment;
        try {
            m_environment = std::move(environment);
            if constexpr (std::is_void_v<Result>) {
                std::invoke(std::forward<Callback>(callback), *m_environment);
                m_environment = std::move(previous);
            } else {
                Result result = std::invoke(std::forward<Callback>(callback), *m_environment);
                m_environment = std::move(previous);
                return result;
            }
        } catch (...) {
            m_environment = std::move(previous);
            throw;
        }
    }

    std::pair<Facts, Facts> factsFor(const std::shared_ptr<ast::Expression>& condition);

    static std::string describe(const std::shared_ptr<ast::Expression>& expression);

    [[nodiscard]] std::shared_ptr<const FalxType> nonNullReceiver(const std::shared_ptr<const FalxType>& type, const ast::Expression& node, const std::shared_ptr<ast::Expression>& receiver, const std::string& action, const bool& optional);

    // Literals
    static std::shared_ptr<const FalxType> expression_NumberLiteral(const ast::NumberLiteral& node, std::optional<std::shared_ptr<const FalxType>> expected = std::nullopt);

    static std::shared_ptr<const FalxType> expression_StringLiteral(const ast::StringLiteral& node, std::optional<std::shared_ptr<const FalxType>> expected = std::nullopt);

    static std::shared_ptr<const FalxType> expression_BooleanLiteral(const ast::BooleanLiteral& node, std::optional<std::shared_ptr<const FalxType>> expected = std::nullopt);

    static std::shared_ptr<const FalxType> expression_NullLiteral(const ast::NullLiteral& node, const std::optional<std::shared_ptr<const FalxType>> &expected = std::nullopt);
    [[nodiscard]] std::shared_ptr<const FalxType> expression_ArrayLiteral(const ast::ArrayLiteral& node, const std::optional<std::shared_ptr<const FalxType>> &expected = std::nullopt);
    [[nodiscard]] std::shared_ptr<const FalxType> expression_MapLiteral(const ast::MapLiteral& node, const std::optional<std::shared_ptr<const FalxType>> &expected = std::nullopt);
    [[nodiscard]] std::shared_ptr<const FalxType> expression_TupleLiteral(const ast::TupleLiteral& node, const std::optional<std::shared_ptr<const FalxType>> &expected = std::nullopt);

    // Variables
    [[nodiscard]] std::shared_ptr<const FalxType> expression_VariableExpression(const ast::VariableExpression& node, std::optional<std::shared_ptr<const FalxType>> expected = std::nullopt) const;
    std::shared_ptr<const FalxType> expression_AssignmentExpression(const ast::AssignmentExpression& node, std::optional<std::shared_ptr<const FalxType>> expected = std::nullopt);
    std::shared_ptr<const FalxType> expression_DestructureAssignmentExpression(const ast::DestructureAssignment& node, std::optional<std::shared_ptr<const FalxType>> expected = std::nullopt);

    static std::vector<std::shared_ptr<const FalxType>> unpackTuple(const std::shared_ptr<const FalxType>& value, const int& count, const ast::SourceLocation& location);

    // Operators
    [[nodiscard]] std::shared_ptr<const FalxType> expression_BinaryExpression(const ast::BinaryExpression& node, std::optional<std::shared_ptr<const FalxType>> expected = std::nullopt);
    [[nodiscard]] std::shared_ptr<const FalxType> expression_UnaryExpression(const ast::UnaryExpression& node, std::optional<std::shared_ptr<const FalxType>> expected = std::nullopt);
    std::shared_ptr<const FalxType> expression_LogicalExpression(const ast::LogicalExpression& node, std::optional<std::shared_ptr<const FalxType>> expected = std::nullopt);
    [[nodiscard]] std::shared_ptr<const FalxType> expression_NullCoalesceExpression(const ast::NullCoalesceExpression& node, std::optional<std::shared_ptr<const FalxType>> expected = std::nullopt);

    // Members
    std::shared_ptr<const FalxType> expression_OptionalChainExpression(const ast::OptionalChainExpression& node, std::optional<std::shared_ptr<const FalxType>> expected = std::nullopt);
    std::shared_ptr<const FalxType> expression_GetExpression(const ast::GetExpression& node, std::optional<std::shared_ptr<const FalxType>> expected = std::nullopt);
    std::shared_ptr<const FalxType> memberType(const std::shared_ptr<const FalxType>& receiver, const std::string& name, const std::shared_ptr<ast::Expression>& object, const ast::SourceLocation& location);
    std::shared_ptr<const FalxType> expression_SetExpression(const ast::SetExpression& node, std::optional<std::shared_ptr<const FalxType>> expected = std::nullopt);
    std::shared_ptr<const FalxType> expression_IndexExpression(const ast::IndexExpression& node, std::optional<std::shared_ptr<const FalxType>> expected = std::nullopt);
    std::shared_ptr<const FalxType> expression_IndexSetExpression(const ast::IndexSetExpression& node, const std::optional<std::shared_ptr<const FalxType>>& expected = std::nullopt);

    // Calls
    std::shared_ptr<const FalxType> expression_FunctionCallExpression(const ast::FunctionCallExpression& node, const std::optional<std::shared_ptr<const FalxType>>& expected = std::nullopt);

    static void requireIndex(const std::shared_ptr<const FalxType>& index, const ast::SourceLocation& location);
    [[noreturn]] static void operatorError(tokens::TokenKind op, const std::shared_ptr<const FalxType>& left, const std::shared_ptr<const FalxType>& right, const ast::SourceLocation& location);
    static void requireTruthy(const std::shared_ptr<const FalxType>& type, const std::shared_ptr<ast::Expression>& operand, const std::string& _operator, const ast::SourceLocation& location);

    static void rejectMaybeNull(const std::shared_ptr<const FalxType>& type, const std::shared_ptr<ast::Expression>& operand, const tokens::TokenKind& _operator, const ast::SourceLocation& location);

    static void requireAssignable(const std::shared_ptr<const FalxType>& expected, const std::shared_ptr<const FalxType>& actual, const std::string& what, const std::optional<ast::SourceLocation>& location = std::nullopt);

};

} // namespace falx::types
