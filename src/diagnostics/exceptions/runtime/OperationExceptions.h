#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "FalxRuntimeException.h"


namespace falx::diagnostics {

class CannotAddWithValueException : public FalxRuntimeException {
public:
    CannotAddWithValueException(const std::string& leftValue, const std::string& rightValue, std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxRuntimeException(std::string("Cannot add ") + std::string(rightValue) + std::string(" to ") + std::string(leftValue), location) {}
};

class CannotCompareToException : public FalxRuntimeException {
public:
    CannotCompareToException(const std::string& leftValue, const std::string& rightValue, std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxRuntimeException(std::string("Cannot compare '") + std::string(leftValue) + std::string("' with '") + std::string(rightValue) + std::string("'"), location) {}
};

class CannotConvertToTypeException : public FalxRuntimeException {
public:
    CannotConvertToTypeException(const std::string& name, const std::string& expectedType, std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxRuntimeException(std::string("Cannot convert '") + std::string(name) + std::string("' to ") + std::string(expectedType), location) {}
};

class CannotDivideByValueException : public FalxRuntimeException {
public:
    CannotDivideByValueException(const std::string& attemptedValue, const std::string& firstObjectName, std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxRuntimeException(std::string("Cannot divide ") + std::string(firstObjectName) + std::string(" by ") + std::string(attemptedValue) + std::string("."), location) {}
};

class CannotEvaluateValueException : public FalxRuntimeException {
public:
    CannotEvaluateValueException(const std::string& leftValue, const std::string& rightValue, std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxRuntimeException(std::string("Cannot evaluate '") + std::string(leftValue) + std::string("' and '") + std::string(rightValue) + std::string("'."), location) {}
};

class CannotInvertValueException : public FalxRuntimeException {
public:
    explicit CannotInvertValueException(const std::string& value, std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxRuntimeException(std::string("Cannot invert '") + std::string(value) + std::string("'"), location) {}
};

class CannotMinusFromValueException : public FalxRuntimeException {
public:
    CannotMinusFromValueException(const std::string& leftValue, const std::string& rightValue, std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxRuntimeException(std::string("Cannot minus ") + std::string(rightValue) + std::string(" from ") + std::string(leftValue), location) {}
};

class CannotModWithValueException : public FalxRuntimeException {
public:
    CannotModWithValueException(const std::string& leftValue, const std::string& rightValue, std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxRuntimeException(std::string("Cannot mod ") + std::string(leftValue) + std::string(" by ") + std::string(rightValue), location) {}
};

class CannotMultiplyByValueException : public FalxRuntimeException {
public:
    CannotMultiplyByValueException(const std::string& attemptedValue, const std::string& firstObjectName, std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxRuntimeException(std::string("Cannot multiply ") + std::string(firstObjectName) + std::string(" by ") + std::string(attemptedValue) + std::string("."), location) {}
};

class DivisionByZeroException : public FalxRuntimeException {
public:
    explicit DivisionByZeroException(std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxRuntimeException("cannot divide by zero", location) {}
};

} // namespace falx::diagnostics
