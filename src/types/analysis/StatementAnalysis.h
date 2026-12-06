//
// Created by SharkBlocks00 on 11/11/2026.
// Copyright (c) Sharx All rights reserved.
//

#pragma once
#include <memory>
#include <set>
#include <vector>

#include "../../ast/ASTNode.h"
#include "../../ast/Expression.h"
#include "../../ast/Statement.h"

namespace falx::types {

bool terminates(const std::vector<std::shared_ptr<ast::Statement>>& statements, bool loopJumps = false);
bool iTerminates(const std::shared_ptr<ast::Statement>& statement, bool loopJumps);

bool containsBreak(const std::vector<std::shared_ptr<ast::Statement>>& statements);

std::vector<ast::ASTNode> children(const ast::ASTNode& node);

std::vector<ast::ASTNode> walk(const ast::ASTNode& node);

template<typename T, std::enable_if_t<std::is_base_of_v<ast::Statement, T> || std::is_base_of_v<ast::Expression, T>, int> = 0>
std::vector<ast::ASTNode> walk(const std::shared_ptr<T>& node) {
    if constexpr (std::is_base_of_v<ast::Statement, T>) {
        return walk(ast::ASTNode{std::static_pointer_cast<ast::Statement>(node)});
    } else {
        return walk(ast::ASTNode{std::static_pointer_cast<ast::Expression>(node)});
    }
}

std::set<std::string> assignedNames(const std::vector<std::shared_ptr<ast::Statement>>& statements);
std::set<std::string> declaredNames(const std::vector<std::shared_ptr<ast::Statement>>& statements);

} // namespace falx::types
