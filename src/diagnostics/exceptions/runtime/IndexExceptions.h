#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "FalxRuntimeException.h"


namespace falx::diagnostics {

/// Anything that prints as an index: integers, sizes or text.
struct IndexText {
    std::string text;
    IndexText(std::string value) : text(std::move(value)) {}
    IndexText(const char* value) : text(value) {}
    IndexText(int value) : text(std::to_string(value)) {}
    IndexText(long value) : text(std::to_string(value)) {}
    IndexText(long long value) : text(std::to_string(value)) {}
    IndexText(unsigned long value) : text(std::to_string(value)) {}
    IndexText(unsigned long long value) : text(std::to_string(value)) {}
};

class CannotHashObjectException : public FalxRuntimeException {
public:
    CannotHashObjectException(const std::string& obj, const std::string& _type, std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxRuntimeException(std::string("Cannot hash ") + std::string(_type) + std::string(" with value of '") + std::string(obj) + std::string("'"), location) {}
};

class IndexInvalidException : public FalxRuntimeException {
public:
    IndexInvalidException(const IndexText& index, std::size_t size, const std::optional<std::string>& type = std::nullopt)
        : FalxRuntimeException("Index '" + index.text + "' is invalid for " + (type ? *type : std::string("structure")) + " with size '" + std::to_string(size) + "'") {}
};

class ArrayIndexInvalidException final : public IndexInvalidException {
public:
    ArrayIndexInvalidException(const IndexText& index, std::size_t size)
        : IndexInvalidException(index, size, std::string("array")) {}
};

class InvalidIndexTypeException : public FalxRuntimeException {
public:
    using FalxRuntimeException::FalxRuntimeException;
};

class MapIndexInvalidException final : public IndexInvalidException {
public:
    MapIndexInvalidException(const IndexText& index, std::size_t size)
        : IndexInvalidException(index, size, std::string("map")) {}
};

class ObjectIsNotIndexableException : public FalxRuntimeException {
public:
    explicit ObjectIsNotIndexableException(const std::string& obj, std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxRuntimeException(std::string("'") + std::string(obj) + std::string("' is not indexable"), location) {}
};

class StringIndexInvalidException final : public IndexInvalidException {
public:
    StringIndexInvalidException(const IndexText& index, std::size_t size)
        : IndexInvalidException(index, size, std::string("string")) {}
};

} // namespace falx::diagnostics
