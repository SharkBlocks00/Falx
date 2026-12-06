#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "../FalxException.h"


namespace falx::diagnostics {

class FalxRuntimeException : public FalxException {
public:
    using FalxException::FalxException;
};

class AssertionFailedException : public FalxRuntimeException {
public:
    explicit AssertionFailedException(const std::optional<std::string>& message = std::nullopt, std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxRuntimeException("Assertion failed" + (message && !message->empty() ? " " + *message : std::string()), location) {}
};

class ExpectedValueException : public FalxRuntimeException {
public:
    using FalxRuntimeException::FalxRuntimeException;
};

class ObjectNotIterableException : public FalxRuntimeException {
public:
    explicit ObjectNotIterableException(const std::string& obj, std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxRuntimeException(std::string("'") + std::string(obj) + std::string("' is not iterable"), location) {}
};

class RecursionDepthExceededException : public FalxRuntimeException {
public:
    explicit RecursionDepthExceededException(std::int64_t maxDepth, std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxRuntimeException(std::string("Maximum recursion depth of ") + std::to_string(maxDepth) + std::string(" exceeded"), location) {}
};

/// The base type a Falx script throws with `throw Exception("...")`.
class FalxThrowable : public FalxRuntimeException {
public:
    using FalxRuntimeException::FalxRuntimeException;
};

/// Raised by a Falx `throw`. One C++ class stands for every exception type a script can construct
/// (they are all created from the `std::exceptions` module), so it carries the Falx-visible type name.
class ThrownException final : public FalxRuntimeException {
public:
    ThrownException(std::string typeName, const std::string& message, std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxRuntimeException(message, std::move(location)), m_typeName(std::move(typeName)) {}

    [[nodiscard]] const std::string& typeName() const noexcept { return m_typeName; }

private:
    std::string m_typeName;
};

} // namespace falx::diagnostics
