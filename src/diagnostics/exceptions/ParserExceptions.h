#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "FalxException.h"


namespace falx::diagnostics {

class FalxParserException : public FalxException {
public:
    using FalxException::FalxException;
};

class BreakOutsideLoopException : public FalxParserException {
public:
    explicit BreakOutsideLoopException(std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxParserException("'break' called outside a valid loop", location) {}
};

class ContinueOutsideLoopException : public FalxParserException {
public:
    explicit ContinueOutsideLoopException(std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxParserException("'continue' called outside a valid loop", location) {}
};

class ReturnOutsideFunctionException : public FalxParserException {
public:
    explicit ReturnOutsideFunctionException(std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxParserException("'return' called outside a valid function", location) {}
};

class InvalidAssignmentTargetException : public FalxParserException {
public:
    explicit InvalidAssignmentTargetException(const std::string& target, std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxParserException(target, location) {}
};

class InvalidDefaultValueCreationException : public FalxParserException {
public:
    explicit InvalidDefaultValueCreationException(const std::string& value, std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxParserException(std::string("Cannot have non default parameter ") + std::string(value) + std::string(" after default parameters."), location) {}
};

class UnexpectedEndOfInputException : public FalxParserException {
public:
    explicit UnexpectedEndOfInputException(const std::string& expected, std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxParserException(expected, location) {}
};

class UnexpectedTokenException : public FalxParserException {
public:
    explicit UnexpectedTokenException(const std::string& message, std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxParserException(message, location) {}
};

} // namespace falx::diagnostics
