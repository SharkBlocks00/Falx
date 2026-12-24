//
// Created by SharkBlocks00 on 10/20/2026.
// Copyright (c) Sharx All rights reserved.
//

#include "Parser.h"

#include "../ast/expressions/AssignmentExpression.h"
#include "../ast/expressions/BinaryExpression.h"
#include "../ast/expressions/DestructureAssignment.h"
#include "../ast/expressions/FunctionCallExpression.h"
#include "../ast/expressions/GetExpression.h"
#include "../ast/expressions/IndexExpression.h"
#include "../ast/expressions/IndexSetExpression.h"
#include "../ast/expressions/LogicalExpression.h"
#include "../ast/expressions/NullCoalesceExpression.h"
#include "../ast/expressions/OptionalChainExpression.h"
#include "../ast/expressions/SetExpression.h"
#include "../ast/expressions/UnaryExpression.h"
#include "../ast/expressions/VariableExpression.h"
#include "../ast/expressions/literals/ArrayLiteral.h"
#include "../ast/expressions/literals/BooleanLiteral.h"
#include "../ast/expressions/literals/MapLiteral.h"
#include "../ast/expressions/literals/NullLiteral.h"
#include "../ast/expressions/literals/NumberLiteral.h"
#include "../ast/expressions/literals/StringLiteral.h"
#include "../ast/expressions/literals/TupleLiteral.h"
#include "../ast/statements/ExpressionStatement.h"
#include "../ast/statements/ThrowStatement.h"
#include "../ast/types/expressions/ArrayTypeExpression.h"
#include "../ast/types/expressions/FunctionTypeExpression.h"
#include "../ast/types/expressions/NamedTypeExpression.h"
#include "../ast/types/expressions/NullableTypeExpression.h"
#include "../ast/types/expressions/TupleTypeExpression.h"
#include "../ast/types/expressions/UnionTypeExpression.h"
#include "../diagnostics/exceptions/ParserExceptions.h"
#include "../diagnostics/exceptions/runtime/ModuleExceptions.h"

namespace falx::parser {

namespace {
std::string expressionClassName(const ast::Expression& e) {
#define FALX_NAME(T) if (dynamic_cast<const ast::T*>(&e)) return #T;
    FALX_NAME(NumberLiteral) FALX_NAME(StringLiteral) FALX_NAME(BooleanLiteral) FALX_NAME(NullLiteral)
    FALX_NAME(ArrayLiteral) FALX_NAME(MapLiteral) FALX_NAME(TupleLiteral) FALX_NAME(BinaryExpression)
    FALX_NAME(LogicalExpression) FALX_NAME(UnaryExpression) FALX_NAME(FunctionCallExpression)
    FALX_NAME(NullCoalesceExpression) FALX_NAME(OptionalChainExpression) FALX_NAME(AssignmentExpression)
    FALX_NAME(SetExpression) FALX_NAME(IndexSetExpression) FALX_NAME(DestructureAssignment)
    FALX_NAME(VariableExpression) FALX_NAME(GetExpression) FALX_NAME(IndexExpression)
#undef FALX_NAME
    return "Expression";
}
}

std::vector<std::shared_ptr<ast::Statement>> Parser::parse() {
    std::vector<std::shared_ptr<ast::Statement>> statements{};

    while (!this->_isAtEnd()) {
        statements.push_back(this->_declaration());
    }
    return statements;
}

ast::TypeExpressionPtr Parser::parseTypeAnnotation() {
    ast::TypeExpressionPtr annotation = this->_typeAnnotation();
    if (!this->_isAtEnd()) {
        throw diagnostics::UnexpectedTokenException("Unexpected " + this->_peek().getLexeme() + " after type annotation", this->_peek().getLocation());
    }
    return annotation;
}

std::shared_ptr<ast::Statement> Parser::_declaration() {
    if (this->_match(tokens::TokenKind::EXPORT)) {
        return this->_exportDeclaration();
    }
    return this->_varDeclaration();
}

std::shared_ptr<ast::Statement> Parser::_varDeclaration(const bool exported) {
    if (this->_match(tokens::TokenKind::LET)) {
        return this->_variableDeclaration(true, exported);
    } if (this->_match(tokens::TokenKind::CONST)) {
        return this->_variableDeclaration(false, exported);
    }
    if (this->_match(tokens::TokenKind::FUNC)) {
        return this->_functionDeclaration(exported);
    } if (this->_match(tokens::TokenKind::STRUCT)) {
        return this->_structDeclaration(exported);
    }
    return this->_statement();
}

std::shared_ptr<ast::Statement> Parser::_statement() {
    if (this->_match(tokens::TokenKind::IF)) {
        return this->_ifStatement();
    }
    if (this->_match(tokens::TokenKind::WHILE)) {
        return this->_whileStatement();
    }
    if (this->_match(tokens::TokenKind::FOREACH)) {
        return this->_foreachStatement();
    }
    if (this->_match(tokens::TokenKind::BREAK)) {
        if (!this->m_insideLoop) {
            throw diagnostics::BreakOutsideLoopException(this->_previous().getLocation());
        }
        return this->_breakStatement();
    }
    if (this->_match(tokens::TokenKind::CONTINUE)) {
        if (!this->m_insideLoop) {
            throw diagnostics::ContinueOutsideLoopException(this->_previous().getLocation());
        }
        return this->_continueStatement();
    }
    if (this->_match(tokens::TokenKind::RETURN)) {
        if (!this->m_insideFunction) {
            throw diagnostics::ReturnOutsideFunctionException(this->_previous().getLocation());
        }
        return this->_returnStatement();
    }
    if (this->_match(tokens::TokenKind::THROW)) {
        return this->_throwStatement();
    }
    if (this->_match(tokens::TokenKind::LEFT_BRACE)) {
        return this->_blockStatement();
    }

    return this->_expressionStatement();
}

ast::TypeExpressionPtr Parser::_typeAnnotation() {
    return this->_unionTypeAnnotation();
}

ast::TypeExpressionPtr Parser::_unionTypeAnnotation() {
    ast::TypeExpressionPtr first = this->_postfixTypeAnnotation();
    std::vector members{first};

    while (this->_match(tokens::TokenKind::PIPE)) {
        members.push_back(this->_postfixTypeAnnotation());
    }

    if (members.size() == 1) {
        return first;
    }

    return std::make_shared<ast::UnionTypeExpression>(first->getLocation(), members);
}

ast::TypeExpressionPtr Parser::_postfixTypeAnnotation() {
    ast::TypeExpressionPtr result = this->_primaryTypeAnnotation();

    while (true) {
        if (this->_match(tokens::TokenKind::QUESTION)) {
            result = std::make_shared<ast::NullableTypeExpression>(result->getLocation(), result);
        } else if (this->_check(tokens::TokenKind::LEFT_BRACKET) && this->_checkNext(tokens::TokenKind::RIGHT_BRACKET)) {
            static_cast<void>(this->_advance());
            static_cast<void>(this->_advance());
            result = std::make_shared<ast::ArrayTypeExpression>(result->getLocation(), result);
        } else {
            return result;
        }
    }
}

ast::TypeExpressionPtr Parser::_primaryTypeAnnotation() {
    if (this->_match(tokens::TokenKind::LEFT_PAREN)) {
        return this->_parenthesisedTypeAnnotation(this->_previous().getLocation());
    }

    if (this->_match(tokens::TokenKind::NULL_LITERAL)) {
        return std::make_shared<ast::NamedTypeExpression>(this->_previous().getLocation(), "null");
    }

    const tokens::Token name = this->_consume(tokens::TokenKind::IDENTIFIER, "Expected a type name");
    std::string qualifiedName = name.getLexeme();

    while (this->_check(tokens::TokenKind::DOT) && this->_checkNext(tokens::TokenKind::IDENTIFIER)) {
        static_cast<void>(this->_advance());
        qualifiedName += "." + this->_advance().getLexeme();
    }

    std::vector<ast::TypeExpressionPtr> arguments;
    if (this->_match(tokens::TokenKind::LESS)) {
        arguments.push_back(this->_typeAnnotation());
        while (this->_match(tokens::TokenKind::COMMA)) {
            arguments.push_back(this->_typeAnnotation());
        }
        this->_consumeTypeArgumentsEnd();
    }

    return std::make_shared<ast::NamedTypeExpression>(name.getLocation(), qualifiedName, arguments);
}

ast::TypeExpressionPtr Parser::_parenthesisedTypeAnnotation(const ast::SourceLocation &location) {
    std::vector<ast::TypeExpressionPtr> elements;
    bool trailingComma = false;

    if (!this->_check(tokens::TokenKind::RIGHT_PAREN)) {
        elements.push_back(this->_typeAnnotation());
        while (this->_match(tokens::TokenKind::COMMA)) {
            trailingComma = true;
            if (this->_check(tokens::TokenKind::RIGHT_PAREN)) { break; }
            elements.push_back(this->_typeAnnotation());
            trailingComma = false;
        }
    }

    static_cast<void>(this->_consume(tokens::TokenKind::RIGHT_PAREN, "Expected ')' after type annotation"));

    if (this->_match(tokens::TokenKind::ARROW)) {
        return std::make_shared<ast::FunctionTypeExpression>(location, elements, this->_typeAnnotation());
    }

    if (elements.empty()) {
        throw diagnostics::UnexpectedTokenException("Expected '->' after '()' in a function type", this->_previous().getLocation());
    }

    if (elements.size() == 1 && !trailingComma) {
        return elements.at(0);
    }

    return std::make_shared<ast::TupleTypeExpression>(location, elements);
}

void Parser::_consumeTypeArgumentsEnd() {
    if (this->_match(tokens::TokenKind::GREATER)) {
        return;
    }

    if (this->_check(tokens::TokenKind::GREATER_EQUAL)) {
        const tokens::Token token = this->_peek();
        const auto location = ast::SourceLocation(token.getLocation().getFilename(), token.getLocation().getLine(), token.getLocation().getColumn() + 1);
        this->m_tokens[this->m_current] = tokens::Token(tokens::TokenKind::EQUAL, "=", std::monostate(), location);
        return;
    }

    throw diagnostics::UnexpectedTokenException("Expected '>' after type arguments", this->_previous().getLocation());
}

std::shared_ptr<ast::Statement> Parser::_expressionStatement() {
    const std::shared_ptr<ast::Expression> expression = this->_expression();

    static_cast<void>(this->_consume(tokens::TokenKind::SEMICOLON, "Expected ';' after expression"));
    return std::make_unique<ast::ExpressionStatement>(expression->getLocation(), expression);
}

std::shared_ptr<ast::Statement> Parser::_exportDeclaration() {
    if (this->m_insideFunction) {
        throw diagnostics::UnexpectedTokenException("Cannot use 'export' inside a function.");
    }
    if (this->m_insideLoop) {
        throw diagnostics::UnexpectedTokenException("Cannot use 'export' inside a loop.");
    }
    if (this->_peek().getTokenKind() == tokens::TokenKind::LET) {
        throw diagnostics::ExportMutableValueException("Cannot export a mutable value.");
    }

    std::vector valid{tokens::TokenKind::CONST, tokens::TokenKind::FUNC, tokens::TokenKind::STRUCT};
    if (const int count = std::count(valid.begin(), valid.end(), this->_peek().getTokenKind()); count == 0) {
        throw diagnostics::UnexpectedTokenException("Expected a declaration after 'export'.");
    }
    return this->_varDeclaration(true);
}

std::shared_ptr<ast::Statement> Parser::_variableDeclaration(const bool &_mutable, const bool exported) {
    if (this->_match(tokens::TokenKind::LEFT_PAREN)) {
        return this->_destructureDeclaration(_mutable, exported);
    }

    const tokens::Token name = this->_consumeIdentifier();
    ast::TypeExpressionPtr typeAnnotation{nullptr};

    if (this->_match(tokens::TokenKind::COLON)) {
        typeAnnotation = this->_typeAnnotation();
    }

    static_cast<void>(this->_consume(tokens::TokenKind::EQUAL, "Expected '=' after variable name"));
    const std::shared_ptr<ast::Expression> initializer = this->_expression();
    static_cast<void>(this->_consume(tokens::TokenKind::SEMICOLON, "Expected ';' after variable declaration"));

    return std::make_shared<ast::VariableDeclaration>(name.getLocation(), name.getLexeme(), initializer, _mutable, exported, typeAnnotation);

}

std::shared_ptr<ast::DestructureDeclaration> Parser::_destructureDeclaration(const bool &_mutable, const bool &exported) {
    const ast::SourceLocation location = this->_previous().getLocation();
    std::vector<std::shared_ptr<ast::VariableExpression>> targets = _destructureTargets(this->_tupleLiteral());

    static_cast<void>(this->_consume(tokens::TokenKind::EQUAL, "Expected '=' after destructuring pattern"));
    const std::shared_ptr<ast::Expression> initializer = this->_expression();
    static_cast<void>(this->_consume(tokens::TokenKind::SEMICOLON, "Expected ';' after variable declaration"));

    return std::make_shared<ast::DestructureDeclaration>(location, targets, initializer, _mutable, exported);
}

std::vector<std::shared_ptr<ast::VariableExpression>> Parser::_destructureTargets(
    const std::shared_ptr<ast::Expression>& pattern
) {
    if (!pattern || typeid(*pattern) != typeid(ast::TupleLiteral)) {
        throw diagnostics::InvalidAssignmentTargetException(
            "A destructuring pattern must be a tuple, use '(a,)' for a single variable",
            pattern ? std::optional<ast::SourceLocation>(pattern->getLocation()) : std::nullopt
        );
    }

    const auto& tuple = static_cast<ast::TupleLiteral&>(*pattern);

    std::vector<std::shared_ptr<ast::VariableExpression>> result;

    for (const auto& element : tuple.getElements()) {
        if (!element || typeid(*element) != typeid(ast::VariableExpression)) {
            throw diagnostics::InvalidAssignmentTargetException(
                "Only variable names can appear in a destructuring pattern",
                element ? std::optional<ast::SourceLocation>(element->getLocation()) : std::nullopt
            );
        }

        result.push_back(std::static_pointer_cast<ast::VariableExpression>(element));
    }

    return result;
}

std::shared_ptr<ast::FunctionDeclaration> Parser::_functionDeclaration(const bool &exported) {
    const tokens::Token name = this->_consumeIdentifier();

    static_cast<void>(this->_consume(tokens::TokenKind::EQUAL, "Expected '=' after function name"));
    static_cast<void>(this->_consume(tokens::TokenKind::DEFINE, "Expected 'define' after function"));
    static_cast<void>(this->_consume(tokens::TokenKind::LEFT_PAREN, "Expected '(' after function 'define'"));

    std::vector<ast::ParameterDefinition> parameters;

    if (!this->_check(tokens::TokenKind::RIGHT_PAREN)) {
        bool defaultCreated = false;
        while (true) {
            const tokens::Token parameter = this->_consume(tokens::TokenKind::IDENTIFIER, "Expected parameter name");

            ast::TypeExpressionPtr paramTypeAnnotation{nullptr};
            std::shared_ptr<ast::Expression> defaultValue;

            if (this->_match(tokens::TokenKind::COLON)) {
                paramTypeAnnotation = this->_typeAnnotation();
            } if (this->_match(tokens::TokenKind::EQUAL)) {
                defaultValue = this->_expression();
                defaultCreated = true;
            } else if (defaultCreated) {
                throw diagnostics::InvalidDefaultValueCreationException(this->_previous().getLexeme(), this->_previous().getLocation());
            }

            parameters.emplace_back(parameter.getLexeme(), defaultValue, paramTypeAnnotation);
            if (!this->_match(tokens::TokenKind::COMMA)) { break; }
        }
    }

    static_cast<void>(this->_consume(tokens::TokenKind::RIGHT_PAREN, "Expected ')' after function parameters"));

    ast::TypeExpressionPtr returnTypeAnnotation{nullptr};
    if (this->_match(tokens::TokenKind::COLON)) {
        returnTypeAnnotation = this->_typeAnnotation();
    }

    static_cast<void>(this->_consumeLeftBrace());

    bool old = this->m_insideFunction;
    bool inLoop = this->m_insideLoop;

    this->m_insideFunction = true;
    this->m_insideLoop = false;

    std::vector<std::shared_ptr<ast::Statement>> body = this->_block();

    this->m_insideFunction = old;
    this->m_insideLoop = inLoop;
    return std::make_shared<ast::FunctionDeclaration>(name.getLocation(), name.getLexeme(), parameters, body, exported, returnTypeAnnotation);
    }

std::shared_ptr<ast::StructDeclaration> Parser::_structDeclaration(const bool &exported) {
    const tokens::Token name = this->_consumeIdentifier();
    static_cast<void>(this->_consumeLeftBrace());
    std::vector<ast::FieldDefinition> fields;
    std::vector<std::shared_ptr<ast::FunctionDeclaration>> methods;

    while (!this->_check(tokens::TokenKind::RIGHT_BRACE)) {
        if (this->_isAtEnd()) {
            throw diagnostics::UnexpectedEndOfInputException("}", this->_peek().getLocation());
        }
        if (this->_peek().getTokenKind() == tokens::TokenKind::IDENTIFIER) {
            const tokens::Token field = this->_consumeIdentifier();

            ast::TypeExpressionPtr fieldType{nullptr};
            std::shared_ptr<ast::Expression> defaultValue;

            if (this->_match(tokens::TokenKind::COLON)) {
                fieldType = this->_typeAnnotation();
            } if (this->_match(tokens::TokenKind::EQUAL)) {
                defaultValue = this->_expression();
            }

            static_cast<void>(this->_consume(tokens::TokenKind::SEMICOLON, "Expected ';' after struct field"));

            fields.emplace_back(field.getLexeme(), defaultValue, fieldType, field.getLocation());
        } else {
            if (this->_match(tokens::TokenKind::FUNC)) {
                auto function = this->_functionDeclaration(false);
                methods.push_back(std::move(function));
            } else {
                throw diagnostics::UnexpectedTokenException("Expected field or method in struct body", this->_peek().getLocation());
            }
        }
    }
    static_cast<void>(this->_consumeRightBrace());
    return std::make_shared<ast::StructDeclaration>(name.getLocation(), name.getLexeme(), fields, std::move(methods), exported);
}

std::shared_ptr<ast::IfStatement> Parser::_ifStatement() {
    const ast::SourceLocation location = this->_previous().getLocation();

    static_cast<void>(this->_consume(tokens::TokenKind::LEFT_PAREN, "Expected '(' after 'if'"));
    std::shared_ptr<ast::Expression> condition = this->_expression();
    static_cast<void>(this->_consume(tokens::TokenKind::RIGHT_PAREN, "Expected ')' after if statement condition"));

    static_cast<void>(this->_consumeLeftBrace());
    std::vector<std::shared_ptr<ast::Statement>> body = this->_block();

    std::shared_ptr<ast::Statement> elseBranch{nullptr};

    if (this->_match(tokens::TokenKind::ELSEIF)) {
        elseBranch = this->_ifStatement();
    } else if (this->_match(tokens::TokenKind::ELSE)) {
        static_cast<void>(this->_consumeLeftBrace());
        elseBranch = std::make_shared<ast::BlockStatement>(location, this->_block());
    }

    return std::make_shared<ast::IfStatement>(location, condition, body, elseBranch);
}

std::shared_ptr<ast::WhileStatement> Parser::_whileStatement() {
    const ast::SourceLocation location = this->_previous().getLocation();

    static_cast<void>(this->_consume(tokens::TokenKind::LEFT_PAREN, "Expected '(' after 'while'"));
    std::shared_ptr<ast::Expression> condition = this->_expression();
    static_cast<void>(this->_consume(tokens::TokenKind::RIGHT_PAREN, "Expected ')' after while statement condition"));

    static_cast<void>(this->_consumeLeftBrace());
    const bool old = this->m_insideLoop;
    this->m_insideLoop = true;

    std::vector<std::shared_ptr<ast::Statement>> body = this->_block();
    this->m_insideLoop = old;
    return std::make_shared<ast::WhileStatement>(location, condition, body);
}

std::vector<std::shared_ptr<ast::Statement>> Parser::_block() {
    std::vector<std::shared_ptr<ast::Statement>> block;

    while (!this->_check(tokens::TokenKind::RIGHT_BRACE) && !this->_isAtEnd()) {
        block.push_back(this->_declaration());
    }

    if (this->_match(tokens::TokenKind::RIGHT_BRACE)) {
        return block;
    }

    throw diagnostics::UnexpectedEndOfInputException("}", this->_peek().getLocation());

}

std::shared_ptr<ast::ForeachStatement> Parser::_foreachStatement() {
    const ast::SourceLocation location = this->_previous().getLocation();

    static_cast<void>(this->_consume(tokens::TokenKind::LEFT_PAREN, "Expected '(' after foreach statement"));
    const std::string variable = this->_consumeIdentifier().getLexeme();
    static_cast<void>(this->_consume(tokens::TokenKind::COLON, "Expected ':' after foreach variable"));

    const std::shared_ptr<ast::Expression> iterable = this->_expression();
    static_cast<void>(this->_consume(tokens::TokenKind::RIGHT_PAREN, "Expected ')' after foreach iterable"));
    static_cast<void>(this->_consumeLeftBrace());

    const bool old = this->m_insideLoop;
    this->m_insideLoop = true;
    std::vector<std::shared_ptr<ast::Statement>> body = this->_block();

    this->m_insideLoop = old;
    return std::make_shared<ast::ForeachStatement>(location, variable, iterable, body);
}

std::shared_ptr<ast::ThrowStatement> Parser::_throwStatement() {
    const ast::SourceLocation location = this->_previous().getLocation();
    const std::shared_ptr<ast::Expression> value = this->_expression();
    static_cast<void>(this->_consumeSemicolon());
    return std::make_shared<ast::ThrowStatement>(location, value);
}

std::shared_ptr<ast::ReturnStatement> Parser::_returnStatement() {
    const ast::SourceLocation location = this->_previous().getLocation();

    if (this->_match(tokens::TokenKind::SEMICOLON)) {
        return std::make_shared<ast::ReturnStatement>(location, nullptr);
    }
    const std::shared_ptr<ast::Expression> value = this->_expression();
    static_cast<void>(this->_consumeSemicolon());
    return std::make_shared<ast::ReturnStatement>(location, value);
}

std::shared_ptr<ast::BreakStatement> Parser::_breakStatement() {
    const ast::SourceLocation location = this->_previous().getLocation();
    static_cast<void>(this->_consumeSemicolon());
    return std::make_shared<ast::BreakStatement>(location);
}

std::shared_ptr<ast::ContinueStatement> Parser::_continueStatement() {
    const ast::SourceLocation location = this->_previous().getLocation();
    static_cast<void>(this->_consumeSemicolon());
    return std::make_shared<ast::ContinueStatement>(location);
}

std::shared_ptr<ast::BlockStatement> Parser::_blockStatement() {
    const ast::SourceLocation location = this->_previous().getLocation();
    const std::vector<std::shared_ptr<ast::Statement>> block = this->_block();
    return std::make_shared<ast::BlockStatement>(location, block);
}

std::shared_ptr<ast::Expression> Parser::_arrayLiteral() {
    const ast::SourceLocation location = this->_previous().getLocation();

    std::vector<std::shared_ptr<ast::Expression>> array;

    if (!this->_check(tokens::TokenKind::RIGHT_BRACKET)) {
        array.push_back(this->_expression());
        while (this->_match(tokens::TokenKind::COMMA)) {
            array.push_back(this->_expression());
        }
    }

    static_cast<void>(this->_consume(tokens::TokenKind::RIGHT_BRACKET, "Expected ']' after array"));
    return std::make_shared<ast::ArrayLiteral>(location, array);
}

std::shared_ptr<ast::Expression> Parser::_mapLiteral() {
    const ast::SourceLocation location = this->_previous().getLocation();

    // Insertion order is kept (a repeated key replaces the value but keeps its first position, like a Python dict).
    std::vector<std::pair<std::string, std::shared_ptr<ast::Expression>>> map;
    const auto put = [&map](const std::string& key, const std::shared_ptr<ast::Expression>& value) {
        for (auto& entry : map) {
            if (entry.first == key) { entry.second = value; return; }
        }
        map.emplace_back(key, value);
    };

    if (!this->_check(tokens::TokenKind::RIGHT_BRACE)) {
        std::string key = this->_consumeIdentifier().getLexeme();
        static_cast<void>(this->_consume(tokens::TokenKind::COLON, "Expected ':' to separate map key and value"));
        std::shared_ptr<ast::Expression> value = this->_expression();
        put(key, value);

        while (this->_match(tokens::TokenKind::COMMA)) {
            key = this->_consumeIdentifier().getLexeme();
            static_cast<void>(this->_consume(tokens::TokenKind::COLON, "Expected ':' to separate map key and value"));
            value = this->_expression();
            put(key, value);
        }
    }

    static_cast<void>(this->_consumeRightBrace());
    return std::make_shared<ast::MapLiteral>(location, map);
}

std::shared_ptr<ast::Expression> Parser::_tupleLiteral() {
    const ast::SourceLocation location = this->_previous().getLocation();

    if (this->_match(tokens::TokenKind::COMMA)) {
        static_cast<void>(this->_consume(tokens::TokenKind::COMMA, "Expected ',' to complete an empty tuple '(,,)'"));
        static_cast<void>(this->_consume(tokens::TokenKind::RIGHT_PAREN, "Expected ')' after an empty tuple '(,,)'"));
        std::vector<std::shared_ptr<ast::Expression>> elements{};
        return std::make_shared<ast::TupleLiteral>(location, elements);
    }

    const std::shared_ptr<ast::Expression> first = this->_expression();

    if (!this->_match(tokens::TokenKind::COMMA)) {
        static_cast<void>(this->_consume(tokens::TokenKind::RIGHT_PAREN, "Expected ')' after an expression"));
        return first;
    }

    std::vector elements{first};

    while (!this->_check(tokens::TokenKind::RIGHT_PAREN)) {
        elements.push_back(this->_expression());
        if (!this->_match(tokens::TokenKind::COMMA)) { break; }
    }

    static_cast<void>(this->_consume(tokens::TokenKind::RIGHT_PAREN, "Expected ')' after tuple elements"));
    return std::make_shared<ast::TupleLiteral>(location, elements);

}

std::shared_ptr<ast::Expression> Parser::_expression() {
    return this->_assignment();
}


std::shared_ptr<ast::Expression> Parser::_assignment() {
    std::shared_ptr<ast::Expression> expression = this->_nullCoalescing();

    if (this->_match(tokens::TokenKind::EQUAL)) {
        const tokens::Token& equals = this->_previous();
        std::shared_ptr<ast::Expression> value = this->_assignment();
        return _buildAssignmentTarget(expression, equals.getLocation(), value);
    }

    for (const auto& [compoundToken, operation] : this->m_compound_assignment_operators) {
        const auto& [baseOp, lexeme] = operation;
        if (this->_match(compoundToken)) {
            const tokens::Token operatorToken = this->_previous();
            std::shared_ptr<ast::Expression> rhs = this->_assignment();

            const auto _operator = tokens::Token(baseOp, std::string{lexeme}, std::monostate(), operatorToken.getLocation());
            return this->_buildCompoundAssignment(expression, operatorToken.getLocation(), _operator, rhs);
        }
    }

    if (this->_match(std::vector{tokens::TokenKind::PLUS_PLUS, tokens::TokenKind::MINUS_MINUS})) {
        const tokens::Token operatorToken = this->_previous();
        tokens::TokenKind baseOp = operatorToken.getTokenKind() == tokens::TokenKind::PLUS_PLUS? tokens::TokenKind::PLUS : tokens::TokenKind::MINUS;
        const std::string lexeme = baseOp == tokens::TokenKind::PLUS? "+" : "-";

        const auto _operator = tokens::Token(baseOp, lexeme, std::monostate(), operatorToken.getLocation());
        std::shared_ptr<ast::Expression> one = std::make_shared<ast::NumberLiteral>(tokens::Token(tokens::TokenKind::NUMBER, "1", 1, operatorToken.getLocation()));

        auto updated = this->_buildCompoundAssignment(expression, operatorToken.getLocation(), _operator, one);
        const bool increment = baseOp == tokens::TokenKind::PLUS;
        const auto inverse = tokens::Token(increment ? tokens::TokenKind::MINUS : tokens::TokenKind::PLUS,
            increment ? "-" : "+", std::monostate(), operatorToken.getLocation()
        );

        return std::make_shared<ast::BinaryExpression>(operatorToken.getLocation(), updated, inverse, one);
    }

    return expression;
}

std::shared_ptr<ast::Expression> Parser::_buildAssignmentTarget(std::shared_ptr<ast::Expression>& target, const ast::SourceLocation &location, std::shared_ptr<ast::Expression>& value) const {
    if (const auto* expr = dynamic_cast<ast::VariableExpression*>(target.get())) {
        return std::make_shared<ast::AssignmentExpression>(location, expr->getName(), value);
    } if (const auto* expr = dynamic_cast<ast::GetExpression*>(target.get())) {
        return std::make_shared<ast::SetExpression>(location, expr->getObject(), expr->getProperty(), value);
    } if (const auto* expr = dynamic_cast<ast::IndexExpression*>(target.get())) {
        return std::make_shared<ast::IndexSetExpression>(location, expr->getObject(), expr->getIndex(), value);
    } if (dynamic_cast<ast::TupleLiteral*>(target.get())) {
        return std::make_shared<ast::DestructureAssignment>(location, _destructureTargets(target), value);
    }

    throw diagnostics::InvalidAssignmentTargetException(expressionClassName(*target), location);
}

std::shared_ptr<ast::Expression> Parser::_buildCompoundAssignment(std::shared_ptr<ast::Expression> &target, const ast::SourceLocation &location, const tokens::Token &_operator, std::shared_ptr<ast::Expression> &rhs) {
    if (const auto* expr = dynamic_cast<ast::VariableExpression*>(target.get())) {
        std::shared_ptr<ast::Expression> combined = std::make_shared<ast::BinaryExpression>(location, target, _operator, rhs);
        return std::make_shared<ast::AssignmentExpression>(location, expr->getName(), combined);
    } if (const auto* expr = dynamic_cast<ast::GetExpression*>(target.get())) {
        return std::make_shared<ast::SetExpression>(location, expr->getObject(), expr->getProperty(), rhs, _operator);
    } if (const auto* expr = dynamic_cast<ast::IndexExpression*>(target.get())) {
        return std::make_shared<ast::IndexSetExpression>(location, expr->getObject(), expr->getIndex(), rhs, _operator);
    }
    throw diagnostics::InvalidAssignmentTargetException(expressionClassName(*target), location);
}

std::shared_ptr<ast::Expression> Parser::_nullCoalescing() {
    std::shared_ptr<ast::Expression> expression = this->_logicalOr();

    if (this->_match(tokens::TokenKind::QUESTION_QUESTION)) {
        const tokens::Token _operator = this->_previous();
        std::shared_ptr<ast::Expression> right = this->_nullCoalescing();
        return std::make_shared<ast::NullCoalesceExpression>(_operator.getLocation(), expression, right);
    }

    return expression;
}

std::shared_ptr<ast::Expression> Parser::_logicalOr() {
    std::shared_ptr<ast::Expression> expression = this->_logicalAnd();

    while (this->_match(tokens::TokenKind::OR)) {
        const tokens::Token& op = this->_previous();

        std::shared_ptr<ast::Expression> right = this->_logicalAnd();

        expression = std::make_shared<ast::LogicalExpression>(op.getLocation(), expression, op, right);
    }

    return expression;
}

std::shared_ptr<ast::Expression> Parser::_logicalAnd() {
    std::shared_ptr<ast::Expression> expression = this->_equality();

    while (this->_match(tokens::TokenKind::AND)) {
        const tokens::Token& op = this->_previous();

        std::shared_ptr<ast::Expression> right = this->_equality();

        expression = std::make_shared<ast::LogicalExpression>(op.getLocation(), expression, op, right);
    }

    return expression;
}

std::shared_ptr<ast::Expression> Parser::_equality() {
    std::shared_ptr<ast::Expression> expression = this->_comparison();

    while (this->_match(std::vector{tokens::TokenKind::EQUAL_EQUAL, tokens::TokenKind::BANG_EQUAL})) {
        const tokens::Token& op = this->_previous();

        std::shared_ptr<ast::Expression> right = this->_comparison();

        expression = std::make_shared<ast::BinaryExpression>(op.getLocation(), expression, op, right);
    }

    return expression;
}

std::shared_ptr<ast::Expression> Parser::_comparison() {
    std::shared_ptr<ast::Expression> expression = this->_addition();

    while (this->_match(std::vector{tokens::TokenKind::LESS, tokens::TokenKind::LESS_EQUAL, tokens::TokenKind::GREATER, tokens::TokenKind::GREATER_EQUAL})) {
        const tokens::Token& op = this->_previous();

        std::shared_ptr<ast::Expression> right = this->_addition();

        expression = std::make_shared<ast::BinaryExpression>(op.getLocation(), expression, op, right);
    }

    return expression;
}

std::shared_ptr<ast::Expression> Parser::_addition() {
    std::shared_ptr<ast::Expression> expression = this->_multiplication();

    while (this->_match(std::vector{tokens::TokenKind::PLUS, tokens::TokenKind::MINUS})) {
        const tokens::Token& op = this->_previous();

        std::shared_ptr<ast::Expression> right = this->_multiplication();

        expression = std::make_shared<ast::BinaryExpression>(op.getLocation(), expression, op, right);
    }

    return expression;
}

std::shared_ptr<ast::Expression> Parser::_multiplication() {
    std::shared_ptr<ast::Expression> expression = this->_unary();

    while (this->_match(std::vector{tokens::TokenKind::STAR, tokens::TokenKind::SLASH, tokens::TokenKind::PERCENT})) {
        const tokens::Token& op = this->_previous();

        std::shared_ptr<ast::Expression> right = this->_unary();

        expression = std::make_shared<ast::BinaryExpression>(op.getLocation(), expression, op, right);
    }

    return expression;
}

std::shared_ptr<ast::Expression> Parser::_unary() {
    if (this->_match(std::vector{tokens::TokenKind::BANG, tokens::TokenKind::MINUS})) {
        const tokens::Token& op = this->_previous();

        const std::shared_ptr<ast::Expression> right = this->_unary();

        return std::make_shared<ast::UnaryExpression>(op.getLocation(), op, right);
    }

    return this->_call();
}

std::shared_ptr<ast::Expression> Parser::_call() {
    std::shared_ptr<ast::Expression> expression = this->_primary();
    bool optionalChain{false};

    while (true) {
        if (this->_match(tokens::TokenKind::LEFT_PAREN)) {
            expression = this->_parseCallArguments(expression);
        } else if (this->_match(tokens::TokenKind::DOT)) {
            const tokens::Token& name = this->_consume(tokens::TokenKind::IDENTIFIER, "Expected property name");
            expression = std::make_shared<ast::GetExpression>(name.getLocation(), expression, name.getLexeme());
        } else if (this->_match(tokens::TokenKind::QUESTION_DOT)) {
            const tokens::Token& name = this->_consume(tokens::TokenKind::IDENTIFIER, "Expected property name after '?.'");
            expression = std::make_shared<ast::GetExpression>(name.getLocation(), expression, name.getLexeme(), true);
            optionalChain = true;
        } else if (this->_check(tokens::TokenKind::QUESTION) && this->_checkNext(tokens::TokenKind::LEFT_BRACKET)) {
            static_cast<void>(this->_advance());
            static_cast<void>(this->_advance());
            std::shared_ptr<ast::Expression> index = this->_expression();
            static_cast<void>(this->_consume(tokens::TokenKind::RIGHT_BRACKET, "Expected ']'"));
            expression = std::make_shared<ast::IndexExpression>(expression->getLocation(), expression, index, true);
            optionalChain = true;
        } else if (this->_match(tokens::TokenKind::LEFT_BRACKET)) {
            std::shared_ptr<ast::Expression> index = this->_expression();
            static_cast<void>(this->_consume(tokens::TokenKind::RIGHT_BRACKET, "Expected ']'"));
            expression = std::make_shared<ast::IndexExpression>(expression->getLocation(), expression, index);
        } else { break; }
    }

    if (optionalChain) {
        expression = std::make_shared<ast::OptionalChainExpression>(expression->getLocation(), expression);
    }
    return expression;
}

std::shared_ptr<ast::Expression> Parser::_parseCallArguments(std::shared_ptr<ast::Expression> &callee) {
    std::vector<std::shared_ptr<ast::Expression>> arguments;

    if (!this->_check(tokens::TokenKind::RIGHT_PAREN)) {
        arguments.push_back(this->_expression());

        while (this->_match(tokens::TokenKind::COMMA)) {
            arguments.push_back(this->_expression());
        }
    }
    const tokens::Token& closing = this->_consume(tokens::TokenKind::RIGHT_PAREN, "Expected ')' after arguments");

    return std::make_shared<ast::FunctionCallExpression>(closing.getLocation(), callee, arguments);
}

std::shared_ptr<ast::Expression> Parser::_primary() {
    if (this->_match(tokens::TokenKind::NUMBER)) {
        return std::make_shared<ast::NumberLiteral>(this->_previous());
    } if (this->_match(tokens::TokenKind::STRING)) {
        return std::make_shared<ast::StringLiteral>(this->_previous());
    } if (this->_match(tokens::TokenKind::IDENTIFIER)) {
        const tokens::Token& identifier = this->_previous();
        return std::make_shared<ast::VariableExpression>(identifier.getLocation(), identifier.getLexeme());
    } if (this->_match(tokens::TokenKind::BOOLEAN)) {
        return std::make_shared<ast::BooleanLiteral>(this->_previous());
    } if (this->_match(tokens::TokenKind::LEFT_PAREN)) {
        return this->_tupleLiteral();
    } if (this->_match(tokens::TokenKind::LEFT_BRACKET)) {
        return this->_arrayLiteral();
    } if (this->_match(tokens::TokenKind::LEFT_BRACE)) {
        return this->_mapLiteral();
    } if (this->_match(tokens::TokenKind::END_OF_FILE)) {
        throw diagnostics::UnexpectedTokenException("Expected expression, found 'EOF'", this->_previous().getLocation());
    } if (this->_match(tokens::TokenKind::NULL_LITERAL)) {
        return std::make_shared<ast::NullLiteral>(this->_previous());
    } if (this->_match(tokens::TokenKind::SEMICOLON)) {
        throw diagnostics::UnexpectedTokenException("Expected expression, found ';'", this->_previous().getLocation());
    } if (this->_match(tokens::TokenKind::ELSEIF)) {
        throw diagnostics::UnexpectedTokenException("Cannot call 'elseif' without a valid if", this->_previous().getLocation());
    } if (this->_match(tokens::TokenKind::ELSE)) {
        throw diagnostics::UnexpectedTokenException("Cannot call 'else' without a valid if", this->_previous().getLocation());
    }
    throw diagnostics::UnexpectedTokenException("Expected expression, found '" + this->_peek().getLexeme() + "'", this->_previous().getLocation());
}


tokens::Token Parser::_consume(const tokens::TokenKind &kind, const std::string &errorMsg) {
    if (this->_check(kind)) {
        return this->_advance();
    }
    throw diagnostics::UnexpectedTokenException(errorMsg, this->_peek().getLocation());
}

tokens::Token Parser::_consumeIdentifier() {
    return this->_consume(tokens::TokenKind::IDENTIFIER, "Expected variable name.");
}

tokens::Token Parser::_consumeSemicolon() {
    return this->_consume(tokens::TokenKind::SEMICOLON, "Expected ';'");
}

tokens::Token Parser::_consumeLeftBrace() {
    return this->_consume(tokens::TokenKind::LEFT_BRACE, "Expected '{'");
}

tokens::Token Parser::_consumeRightBrace() {
    return this->_consume(tokens::TokenKind::RIGHT_BRACE, "Expected '}'");
}

tokens::Token Parser::_advance() {
    const tokens::Token& token = this->m_tokens.at(this->m_current);
    this->m_current++;
    return token;
}

bool Parser::_match(const std::vector<tokens::TokenKind>& args) {
    for (const auto& token : args) {
        if (this->_check(token)) {
            static_cast<void>(this->_advance());
            return true;
        }
    }
    return false;
}

bool Parser::_match(const tokens::TokenKind &arg) {
    if (this->_check(arg)) {
        static_cast<void>(this->_advance());
        return true;
    }
    return false;
}

tokens::Token Parser::_previous() {
    return this->m_tokens.at(this->m_current-1);
}

tokens::Token Parser::_peek() {
    return this->m_tokens.at(this->m_current);
}

tokens::Token Parser::_peekNext() {
    if (static_cast<std::size_t>(this->m_current) + 1 >= this->m_tokens.size()) {
        return this->m_tokens.back();
    }
    return this->m_tokens.at(this->m_current + 1);
}

bool Parser::_check(const tokens::TokenKind &kind) {
    return this->_peek().getTokenKind() == kind;
}

bool Parser::_checkNext(const tokens::TokenKind &kind) {
    if (static_cast<std::size_t>(this->m_current) + 1 >= this->m_tokens.size()) {
        return false;
    }
    return this->_peekNext().getTokenKind() == kind;
}

bool Parser::_isAtEnd() {
    return this->_peek().getTokenKind() == tokens::TokenKind::END_OF_FILE;
}

} // namespace falx::parser
