#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "FalxRuntimeException.h"


namespace falx::diagnostics {

class AssignToConstantException : public FalxRuntimeException {
public:
    explicit AssignToConstantException(const std::string& name, std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxRuntimeException(std::string("Cannot assign to constant '") + std::string(name) + std::string("'"), location) {}
};

class DestructureCountException : public FalxRuntimeException {
public:
    DestructureCountException(std::int64_t expected, std::int64_t actual, std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxRuntimeException("Cannot destructure a tuple with " + std::to_string(actual) + " element" + (actual == 1 ? "" : "s") + " into " + std::to_string(expected) + " variable" + (expected == 1 ? "" : "s"), location) {}
};

class FunctionAlreadyExistsException : public FalxRuntimeException {
public:
    explicit FunctionAlreadyExistsException(const std::string& name, std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxRuntimeException(std::string("Function '") + std::string(name) + std::string("' already exists"), location) {}
};

class UndefinedVariableException : public FalxRuntimeException {
public:
    explicit UndefinedVariableException(const std::string& name, std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxRuntimeException(std::string("undefined variable '") + std::string(name) + std::string("'"), location) {}
};

class VariableAlreadyExistsException : public FalxRuntimeException {
public:
    explicit VariableAlreadyExistsException(const std::string& name, std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxRuntimeException(std::string("Variable '") + std::string(name) + std::string("' already exists"), location) {}
};

} // namespace falx::diagnostics
