#pragma once

#include <concepts>
#include <exception>
#include <memory>
#include <optional>
#include <string>
#include <type_traits>
#include <utility>

#include "../../ast/SourceLocation.h"

namespace falx::diagnostics {

/// Root of every error Falx can report (lexer, parser, type checker, runtime, CLI).
///
/// An exception starts life without a location; the innermost AST node that sees
/// it attaches its own via `withLocation`, and outer nodes never overwrite it.
class FalxException : public std::exception {
public:
    explicit FalxException(std::string message,
                           std::optional<ast::SourceLocation> location = std::nullopt,
                           std::shared_ptr<const FalxException> cause = nullptr)
        : m_message(std::move(message)), m_location(std::move(location)), m_cause(std::move(cause)) {}

    ~FalxException() override = default;

    [[nodiscard]] const char* what() const noexcept override { return m_message.c_str(); }

    /// Sets the location if one has not been set yet. Returns void on purpose:
    /// `throw e.withLocation(...)` would copy-slice `e` down to FalxException.
    /// Use `diagnostics::located(...)` for temporaries, or `catch (...) { e.withLocation(l); throw; }`.
    void withLocation(const ast::SourceLocation& location) noexcept {
        if (!m_location.has_value()) {
            m_location = location;
        }
    }

    /// Unconditionally replaces the location (used when errors inside the standard library are blamed on the call site).
    void relocate(const ast::SourceLocation& location) noexcept { m_location = location; }

    [[nodiscard]] const std::string& getMessage() const noexcept { return m_message; }
    [[nodiscard]] const std::optional<ast::SourceLocation>& getLocation() const noexcept { return m_location; }
    [[nodiscard]] const std::shared_ptr<const FalxException>& getCause() const noexcept { return m_cause; }

    void setMessage(std::string message) { m_message = std::move(message); }

private:
    std::string m_message;
    std::optional<ast::SourceLocation> m_location;
    std::shared_ptr<const FalxException> m_cause;
};

/// `throw located(SomeException{...}, location);` keeps the dynamic type intact.
template <typename E>
    requires std::derived_from<std::remove_cvref_t<E>, FalxException>
[[nodiscard]] std::remove_cvref_t<E> located(E&& exception, const ast::SourceLocation& location) {
    std::remove_cvref_t<E> result{std::forward<E>(exception)};
    result.withLocation(location);
    return result;
}

/// Runs `fn`; any FalxException that escapes without a location gets `location` and is rethrown unchanged.
template <typename F>
decltype(auto) withLocationOnError(const ast::SourceLocation& location, F&& fn) {
    try {
        return std::forward<F>(fn)();
    } catch (FalxException& e) {
        e.withLocation(location);
        throw;
    }
}

} // namespace falx::diagnostics
