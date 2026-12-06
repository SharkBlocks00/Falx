#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "IOException.h"


namespace falx::diagnostics {

class NotADirectoryException : public IOErrorException {
public:
    explicit NotADirectoryException(const std::string& path, std::optional<ast::SourceLocation> location = std::nullopt)
        : IOErrorException(std::string("'") + std::string(path) + std::string("' is not a directory."), location) {}
};

class NotAFileException : public IOErrorException {
public:
    explicit NotAFileException(const std::string& path, std::optional<ast::SourceLocation> location = std::nullopt)
        : IOErrorException(std::string("'") + std::string(path) + std::string("' is not a file."), location) {}
};

class PermissionDeniedException : public IOErrorException {
public:
    explicit PermissionDeniedException(const std::string& path, std::optional<ast::SourceLocation> location = std::nullopt)
        : IOErrorException(std::string("You do not have permission to work on '") + std::string(path) + std::string("'."), location) {}
};

} // namespace falx::diagnostics
