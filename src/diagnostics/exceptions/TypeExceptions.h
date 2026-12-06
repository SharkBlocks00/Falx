#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "FalxException.h"


namespace falx::diagnostics {

class FalxTypeException : public FalxException {
public:
    using FalxException::FalxException;
};

class InvalidTypeAnnotationException : public FalxTypeException {
public:
    explicit InvalidTypeAnnotationException(const std::string& message, std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxTypeException(message, location) {}
};

class MissingReturnException : public FalxTypeException {
public:
    MissingReturnException(const std::string& function, const std::string& returnType, std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxTypeException(std::string("Not all code paths in function '") + std::string(function) + std::string("' return a value of type '") + std::string(returnType) + std::string("'"), location) {}
};

class NullableValueException : public FalxTypeException {
public:
    explicit NullableValueException(const std::string& message, std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxTypeException(message, location) {}
};

class TypeMismatchException : public FalxTypeException {
public:
    explicit TypeMismatchException(const std::string& message, std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxTypeException(message, location) {}
};

class UnknownTypeException : public FalxTypeException {
public:
    explicit UnknownTypeException(const std::string& name, std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxTypeException(std::string("Unknown type '") + std::string(name) + std::string("'"), location) {}
};

class VoidValueException : public FalxTypeException {
public:
    explicit VoidValueException(const std::string& message, std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxTypeException(message, location) {}
};

/// Raised when the type checker meets a construct it cannot check.
class TypeCheckError : public FalxTypeException {
public:
    using FalxTypeException::FalxTypeException;
};

} // namespace falx::diagnostics
