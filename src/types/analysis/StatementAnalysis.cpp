//
// Created by SharkBlocks00 on 11/11/2026.
// Copyright (c) Sharx All rights reserved.
//

#include "StatementAnalysis.h"

#include <algorithm>

#include "../../ast/expressions/literals/BooleanLiteral.h"
#include "../../ast/expressions/AssignmentExpression.h"
#include "../../ast/expressions/BinaryExpression.h"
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
#include "../../ast/expressions/literals/ArrayLiteral.h"
#include "../../ast/expressions/literals/MapLiteral.h"
#include "../../ast/expressions/literals/TupleLiteral.h"
#include "../../ast/statements/BlockStatement.h"
#include "../../ast/statements/BreakStatement.h"
#include "../../ast/statements/ContinueStatement.h"
#include "../../ast/statements/IfStatement.h"
#include "../../ast/statements/DestructureDeclaration.h"
#include "../../ast/statements/ExpressionStatement.h"
#include "../../ast/statements/ForeachStatement.h"
#include "../../ast/statements/FunctionDeclaration.h"
#include "../../ast/statements/ReturnStatement.h"
#include "../../ast/statements/StructDeclaration.h"
#include "../../ast/statements/ThrowStatement.h"
#include "../../ast/statements/VariableDeclaration.h"
#include "../../ast/statements/WhileStatement.h"

namespace falx::types {

bool terminates(const std::vector<std::shared_ptr<ast::Statement> > &statements, const bool loopJumps) {
    return std::any_of(statements.begin(), statements.end(),
    [&](const std::shared_ptr<ast::Statement>& statement) {
        return iTerminates(statement, loopJumps);
    });
}

bool iTerminates(const std::shared_ptr<ast::Statement>& statement, bool loopJumps) {
    const auto* returns = dynamic_cast<const ast::ReturnStatement*>(statement.get());
    const auto* throws = dynamic_cast<const ast::ThrowStatement*>(statement.get());
    if (returns || throws) {
        return true;
    }

    const auto* breaks = dynamic_cast<const ast::BreakStatement*>(statement.get());
    const auto* continues = dynamic_cast<const ast::ContinueStatement*>(statement.get());
    if (breaks || continues) {
        return loopJumps;
    }

    if (const auto* block = dynamic_cast<const ast::BlockStatement*>(statement.get())) {
        return terminates(block->getStatements(), loopJumps);
    }

    if (const auto* ifS = dynamic_cast<const ast::IfStatement*>(statement.get())) {
        return ifS->getElseBody() && terminates(ifS->getStatements(), loopJumps)
            && iTerminates(ifS->getElseBody(), loopJumps);
    }

    if (const auto* whileS = dynamic_cast<const ast::WhileStatement*>(statement.get())) {
        const auto* isBool = dynamic_cast<const ast::BooleanLiteral*>(whileS->getCondition().get());

        return isBool && isBool->getValue() && !containsBreak(whileS->getBody());
    }

    return false;
}

bool containsBreak(const std::vector<std::shared_ptr<ast::Statement>>& statements) {
    for (const auto& statement : statements) {
        for (auto nodes = walk(std::variant<std::shared_ptr<ast::Statement>, std::shared_ptr<ast::Expression>>{statement}); const auto& node : nodes) {
            const bool isBreak = std::visit([]<typename T0>(const T0& ptr) {
                using T = std::decay_t<T0>::element_type;

                if constexpr (std::is_base_of_v<ast::Statement, T>) {
                    return std::dynamic_pointer_cast<ast::BreakStatement>(ptr) != nullptr;
                }

                return false;
            }, node);

            if (isBreak) {
                return true;
            }
        }
    }
    return false;
}

namespace {


class ChildCollector {
public:
    std::vector<ast::ASTNode> result;

    void add(const std::shared_ptr<ast::Expression>& expression) {
        if (expression) { result.emplace_back(expression); }
    }
    void add(const std::shared_ptr<ast::Statement>& statement) {
        if (statement) { result.emplace_back(statement); }
    }

    template<typename T>
    void addAll(const std::vector<std::shared_ptr<T>>& nodes) {
        for (const auto& node : nodes) {
            add(node);
        }
    }


    template<typename T>
    void addDefaults(const std::vector<T>& definitions) {
        for (const auto& definition : definitions) {
            add(definition.getDefaultValue());
        }
    }

    void collect(const ast::Expression& e) {
        if (const auto* n = dynamic_cast<const ast::AssignmentExpression*>(&e)) {
            add(n->getValue());
        }
        else if (const auto* n = dynamic_cast<const ast::BinaryExpression*>(&e)) {
        add(n->getLeft()); add(n->getRight()); }
        else if (const auto* n = dynamic_cast<const ast::LogicalExpression*>(&e)) {
            add(n->getLeft()); add(n->getRight());
        }
        else if (const auto* n = dynamic_cast<const ast::NullCoalesceExpression*>(&e)) {
            add(n->getLeft()); add(n->getRight());
        }
        else if (const auto* n = dynamic_cast<const ast::DestructureAssignment*>(&e)) {
            addAll(n->getTargets()); add(n->getValue());
        }
        else if (const auto* n = dynamic_cast<const ast::FunctionCallExpression*>(&e)) {
            add(n->getCallee()); addAll(n->getArguments());
        }
        else if (const auto* n = dynamic_cast<const ast::GetExpression*>(&e)) {
            add(n->getObject());
        }
        else if (const auto* n = dynamic_cast<const ast::IndexExpression*>(&e)) {
            add(n->getObject()); add(n->getIndex());
        }
        else if (const auto* n = dynamic_cast<const ast::IndexSetExpression*>(&e)) {
            add(n->getObject()); add(n->getIndex()); add(n->getValue());
        }
        else if (const auto* n = dynamic_cast<const ast::OptionalChainExpression*>(&e)) {
            add(n->getChain());
        }
        else if (const auto* n = dynamic_cast<const ast::SetExpression*>(&e)) {
            add(n->getObject()); add(n->getValue());
        }
        else if (const auto* n = dynamic_cast<const ast::UnaryExpression*>(&e)) {
            add(n->getExpression());
        }
        else if (const auto* n = dynamic_cast<const ast::ArrayLiteral*>(&e)) {
            addAll(n->getElements());
        }
        else if (const auto* n = dynamic_cast<const ast::TupleLiteral*>(&e)) {
            addAll(n->getElements());
        }
        else if (const auto* n = dynamic_cast<const ast::MapLiteral*>(&e)) {
            for (const auto& entry : n->getValues()) {
                add(entry.second);
            }
        }
    }

    void collect(const ast::Statement& s) {
        if (const auto* n = dynamic_cast<const ast::BlockStatement*>(&s)) {
            addAll(n->getStatements());
        }
        else if (const auto* n = dynamic_cast<const ast::DestructureDeclaration*>(&s)) {
            add(n->getInitializer());
        }
        else if (const auto* n = dynamic_cast<const ast::ExpressionStatement*>(&s)) {
            add(n->getExpression());
        }
        else if (const auto* n = dynamic_cast<const ast::ForeachStatement*>(&s)) {
            add(n->getIterable()); addAll(n->getBody());
        }
        else if (const auto* n = dynamic_cast<const ast::FunctionDeclaration*>(&s)) {
            addDefaults(n->getParameters()); addAll(n->getBody());
        }
        else if (const auto* n = dynamic_cast<const ast::IfStatement*>(&s)) {
            add(n->getCondition()); addAll(n->getBody()); add(n->getElseBody());
        }
        else if (const auto* n = dynamic_cast<const ast::ReturnStatement*>(&s)) {
            add(n->getValue());
        }
        else if (const auto* n = dynamic_cast<const ast::ThrowStatement*>(&s)) {
            add(n->getValue());
        }
        else if (const auto* n = dynamic_cast<const ast::StructDeclaration*>(&s)) {
            addDefaults(n->getFields()); addAll(n->getMethods());
        }
        else if (const auto* n = dynamic_cast<const ast::VariableDeclaration*>(&s)) {
            add(n->getInitializer());
        }
        else if (const auto* n = dynamic_cast<const ast::WhileStatement*>(&s)) {
            add(n->getCondition()); addAll(n->getBody());
        }
    }
};

} // namespace

std::vector<ast::ASTNode> children(const ast::ASTNode& node) {
    ChildCollector collector;
    std::visit([&](const auto& pointer) { if (pointer) { collector.collect(*pointer); } }, node);

    return std::move(collector.result);
}

std::vector<ast::ASTNode> walk(const ast::ASTNode& node) {
    std::vector<ast::ASTNode> result;
    if (std::visit([](const auto& pointer) { return static_cast<bool>(pointer); }, node)) {
        result.push_back(node);
    }

    for (const auto& child : children(node)) {
        const auto descendants = walk(child);
        result.insert(result.end(), descendants.begin(), descendants.end());
    }

    return result;
}

std::set<std::string> assignedNames(const std::vector<std::shared_ptr<ast::Statement> > &statements) {
    std::set<std::string> names;

    for (const auto& statement : statements) {
        for (const auto& node : walk(statement)) {
            std::visit([&](const auto& ptr) {
                if (const auto* assign = dynamic_cast<const ast::AssignmentExpression*>(ptr.get())) {
                    names.insert(assign->getName());
                }
                else if (const auto* destructure = dynamic_cast<const ast::DestructureAssignment*>(ptr.get())) {
                    for (const auto& target : destructure->getTargets()) {
                        names.insert(target->getName());
                    }
                }
            }, node);
        }
    }

    return names;
}

std::set<std::string> declaredNames(const std::vector<std::shared_ptr<ast::Statement> > &statements) {
    std::set<std::string> names;

    for (const auto& statement : statements) {
        const auto* isVar = dynamic_cast<const ast::VariableDeclaration*>(statement.get());
        const auto* isFun = dynamic_cast<const ast::FunctionDeclaration*>(statement.get());
        const auto* isStr = dynamic_cast<const ast::StructDeclaration*>(statement.get());

        if (isVar || isFun || isStr) {
            names.insert(isVar? isVar->getName() : isFun? isFun->getName() : isStr->getName());
        }
        else if (const auto* destructure = dynamic_cast<const ast::DestructureDeclaration*>(statement.get())) {
            for (const auto& target : destructure->getTargets()) {
                names.insert(target->getName());
            }
        }
    }

    return names;
}

} // namespace falx::types
