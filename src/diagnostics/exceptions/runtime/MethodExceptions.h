#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "FalxRuntimeException.h"


namespace falx::diagnostics {

class DuplicateParameterException : public FalxRuntimeException {
public:
    explicit DuplicateParameterException(const std::string& parameter, std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxRuntimeException(std::string("Duplicate parameter '") + std::string(parameter) + std::string("'"), location) {}
};

class InvalidArgumentCountException : public FalxRuntimeException {
public:
    InvalidArgumentCountException(std::optional<std::int64_t> count = std::nullopt, std::optional<std::int64_t> expected = std::nullopt, const std::optional<std::string>& message = std::nullopt, std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxRuntimeException((message && !message->empty()) ? *message : "Expected " + (expected ? std::to_string(*expected) : std::string("None")) + " arguments, but got " + (count ? std::to_string(*count) : std::string("None")), location) {}
};

class ObjectNotCallableException : public FalxRuntimeException {
public:
    explicit ObjectNotCallableException(const std::string& obj, std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxRuntimeException(std::string("'") + std::string(obj) + std::string("' is not callable"), location) {}
};

} // namespace falx::diagnostics
