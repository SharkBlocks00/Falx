#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "FalxRuntimeException.h"


namespace falx::diagnostics {

class ImmutableValueException : public FalxRuntimeException {
public:
    explicit ImmutableValueException(const std::string& typeName, std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxRuntimeException(std::string("Cannot modify an immutable ") + std::string(typeName), location) {}
};

class UnexpectedTypeException : public FalxRuntimeException {
public:
    UnexpectedTypeException(const std::string& expected, const std::string& given, std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxRuntimeException(std::string("Expected ") + std::string(expected) + std::string(", but got '") + std::string(given) + std::string("'"), location) {}
};

} // namespace falx::diagnostics
