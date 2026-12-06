#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "IOException.h"


namespace falx::diagnostics {

class FileClosedException : public IOErrorException {
public:
    explicit FileClosedException(const std::string& path, std::optional<ast::SourceLocation> location = std::nullopt)
        : IOErrorException(std::string("File '") + std::string(path) + std::string("' has already been closed."), location) {}
};

class InvalidFileModeException : public IOErrorException {
public:
    explicit InvalidFileModeException(const std::string& mode, std::optional<ast::SourceLocation> location = std::nullopt)
        : IOErrorException(std::string("Invalid file opening mode '") + std::string(mode) + std::string("'."), location) {}
};

} // namespace falx::diagnostics
