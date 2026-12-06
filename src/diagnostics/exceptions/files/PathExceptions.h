#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "IOException.h"


namespace falx::diagnostics {

class FileAlreadyExistsException : public IOErrorException {
public:
    explicit FileAlreadyExistsException(const std::string& path, std::optional<ast::SourceLocation> location = std::nullopt)
        : IOErrorException(std::string("File '") + std::string(path) + std::string("' already exists."), location) {}
};

class FileNotFoundException : public IOErrorException {
public:
    explicit FileNotFoundException(const std::string& path, std::optional<ast::SourceLocation> location = std::nullopt)
        : IOErrorException(std::string("File '") + std::string(path) + std::string("' does not exist."), location) {}
};

class InvalidPathException : public IOErrorException {
public:
    explicit InvalidPathException(const std::string& path, std::optional<ast::SourceLocation> location = std::nullopt)
        : IOErrorException(std::string("Path'") + std::string(path) + std::string("' is invalid."), location) {}
};

} // namespace falx::diagnostics
