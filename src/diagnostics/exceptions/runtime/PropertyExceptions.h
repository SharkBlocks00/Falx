#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "FalxRuntimeException.h"


namespace falx::diagnostics {

class CannotAccessPropertyException : public FalxRuntimeException {
public:
    using FalxRuntimeException::FalxRuntimeException;
};

class CannotSetPropertyException : public FalxRuntimeException {
public:
    CannotSetPropertyException(const std::string& obj, const std::string& propertyName, std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxRuntimeException(std::string("'") + std::string(obj) + std::string("' has no settable property '") + std::string(propertyName) + std::string("'"), location) {}
};

} // namespace falx::diagnostics
