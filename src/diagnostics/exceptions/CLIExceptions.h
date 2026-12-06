#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "FalxException.h"


namespace falx::diagnostics {

class FalxCLIException : public FalxException {
public:
    using FalxException::FalxException;
};

class InvalidFileTypeException : public FalxCLIException {
public:
    explicit InvalidFileTypeException(const std::string& flag, std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxCLIException(std::string("Invalid filetype after '") + std::string(flag) + std::string("'"), location) {}
};

class MissingFilenameException : public FalxCLIException {
public:
    explicit MissingFilenameException(const std::string& flag, std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxCLIException(std::string("Missing filename after '") + std::string(flag) + std::string("'"), location) {}
};

} // namespace falx::diagnostics
