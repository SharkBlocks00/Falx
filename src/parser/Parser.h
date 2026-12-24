//
// Created by SharkBlocks00 on 10/20/2026.
// Copyright (c) Sharx All rights reserved.
//

#pragma once
#include <map>
#include <vector>

#include "../ast/Statement.h"
#include "../ast/statements/BlockStatement.h"
#include "../ast/statements/BreakStatement.h"
#include "../ast/statements/ForeachStatement.h"
#include "../ast/statements/IfStatement.h"
#include "../ast/statements/VariableDeclaration.h"
#include "../ast/statements/WhileStatement.h"
#include "../ast/statements/ContinueStatement.h"
#include "../ast/statements/DestructureDeclaration.h"
#include "../ast/statements/FunctionDeclaration.h"
#include "../ast/statements/ReturnStatement.h"
#include "../ast/statements/ThrowStatement.h"
#include "../ast/statements/StructDeclaration.h"
#include "../tokens/Token.h"
#include "diagnostics/DiagnosticDefinition.h"
#include "diagnostics/exceptions/runtime/FalxRuntimeException.h"

namespace falx::parser {

class Parser {
private:
    std::vector<tokens::Token> m_tokens;
    int m_current{0};
    bool m_insideFunction{false};
    bool m_insideLoop{false};

    const std::map<tokens::TokenKind, std::tuple<tokens::TokenKind, char>> m_compound_assignment_operators
     = {
        { tokens::TokenKind::PLUS_EQUAL, {tokens::TokenKind::PLUS, '+'}},
        {tokens::TokenKind::MINUS_EQUAL, {tokens::TokenKind::MINUS, '-'}},
        {tokens::TokenKind::STAR_EQUAL, {tokens::TokenKind::STAR, '*'}},
        {tokens::TokenKind::SLASH_EQUAL, {tokens::TokenKind::SLASH, '/'}},
        {tokens::TokenKind::PERCENT_EQUAL, {tokens::TokenKind::PERCENT, '%'}}
    };

    [[nodiscard]] std::shared_ptr<ast::Statement> _declaration();
    [[nodiscard]] std::shared_ptr<ast::Statement> _varDeclaration(bool exported=false);
    [[nodiscard]] std::shared_ptr<ast::Expression> _expression();
    [[nodiscard]] std::shared_ptr<ast::Expression> _assignment();

    [[nodiscard]] std::shared_ptr<ast::Expression> _buildAssignmentTarget(std::shared_ptr<ast::Expression> &target, const ast::SourceLocation &location, std::shared_ptr<ast::Expression> &value) const;
    [[nodiscard]] static std::shared_ptr<ast::Expression> _buildCompoundAssignment(std::shared_ptr<ast::Expression> &target, const ast::SourceLocation& location, const tokens::Token& _operator, std::shared_ptr<ast::Expression>& rhs);
    [[nodiscard]] std::shared_ptr<ast::Expression> _nullCoalescing();
    [[nodiscard]] std::shared_ptr<ast::Expression> _parseCallArguments(std::shared_ptr<ast::Expression>& callee);

    [[nodiscard]] std::shared_ptr<ast::Expression> _logicalOr();
    [[nodiscard]] std::shared_ptr<ast::Expression> _logicalAnd();
    [[nodiscard]] std::shared_ptr<ast::Expression> _equality();
    [[nodiscard]] std::shared_ptr<ast::Expression> _comparison();
    [[nodiscard]] std::shared_ptr<ast::Expression> _addition();
    [[nodiscard]] std::shared_ptr<ast::Expression> _multiplication();
    [[nodiscard]] std::shared_ptr<ast::Expression> _unary();
    [[nodiscard]] std::shared_ptr<ast::Expression> _call();
    [[nodiscard]] std::shared_ptr<ast::Expression> _primary();


    [[nodiscard]] std::shared_ptr<ast::Statement> _statement();
    [[nodiscard]] std::shared_ptr<ast::Statement> _expressionStatement();
    [[nodiscard]] std::shared_ptr<ast::Statement> _exportDeclaration();

    [[nodiscard]] std::shared_ptr<ast::Statement> _variableDeclaration(const bool &_mutable = false, bool exported = false);

    [[nodiscard]] std::shared_ptr<ast::IfStatement> _ifStatement();
    [[nodiscard]] std::shared_ptr<ast::WhileStatement> _whileStatement();
    [[nodiscard]] std::shared_ptr<ast::ForeachStatement> _foreachStatement();
    [[nodiscard]] std::shared_ptr<ast::BreakStatement> _breakStatement();
    [[nodiscard]] std::shared_ptr<ast::ContinueStatement> _continueStatement();
    [[nodiscard]] std::shared_ptr<ast::ReturnStatement> _returnStatement();
    [[nodiscard]] std::shared_ptr<ast::ThrowStatement> _throwStatement();
    [[nodiscard]] std::shared_ptr<ast::BlockStatement> _blockStatement();

    [[nodiscard]] std::shared_ptr<ast::FunctionDeclaration> _functionDeclaration(const bool &exported = false);
    [[nodiscard]] std::shared_ptr<ast::StructDeclaration> _structDeclaration(const bool &exported = false);

    [[nodiscard]] std::shared_ptr<ast::DestructureDeclaration> _destructureDeclaration(const bool& _mutable, const bool& exported = false);
    [[nodiscard]] static std::vector<std::shared_ptr<ast::VariableExpression>> _destructureTargets(const std::shared_ptr<ast::Expression>& pattern);

    [[nodiscard]] std::vector<std::shared_ptr<ast::Statement>> _block();

    [[nodiscard]] std::shared_ptr<ast::Expression> _arrayLiteral();
    [[nodiscard]] std::shared_ptr<ast::Expression> _mapLiteral();
    [[nodiscard]] std::shared_ptr<ast::Expression> _tupleLiteral();

    [[nodiscard]] ast::TypeExpressionPtr _typeAnnotation();
    [[nodiscard]] ast::TypeExpressionPtr _unionTypeAnnotation();
    [[nodiscard]] ast::TypeExpressionPtr _postfixTypeAnnotation();
    [[nodiscard]] ast::TypeExpressionPtr _primaryTypeAnnotation();
    [[nodiscard]] ast::TypeExpressionPtr _parenthesisedTypeAnnotation(const ast::SourceLocation& location);

    void _consumeTypeArgumentsEnd();

    [[nodiscard]] bool _isAtEnd();
    [[nodiscard]] tokens::Token _advance();

    [[nodiscard]] tokens::Token _consume(const tokens::TokenKind& kind, const std::string& errorMsg);
    [[nodiscard]] tokens::Token _consumeIdentifier();
    [[nodiscard]] tokens::Token _consumeSemicolon();
    [[nodiscard]] tokens::Token _consumeLeftBrace();
    [[nodiscard]] tokens::Token _consumeRightBrace();

    [[nodiscard]] bool _match(const std::vector<tokens::TokenKind>& args);
    [[nodiscard]] bool _match(const tokens::TokenKind& arg);
    [[nodiscard]] bool _checkNext(const tokens::TokenKind& kind);
    [[nodiscard]] bool _check(const tokens::TokenKind& kind);
    [[nodiscard]] tokens::Token _previous();
    [[nodiscard]] tokens::Token _peekNext();
    [[nodiscard]] tokens::Token _peek();
public:
    explicit Parser(const std::vector<tokens::Token> &tokens) : m_tokens{tokens} {}

    [[nodiscard]] std::vector<std::shared_ptr<ast::Statement>> parse();
    [[nodiscard]] ast::TypeExpressionPtr parseTypeAnnotation();
};

} // namespace falx::parser
