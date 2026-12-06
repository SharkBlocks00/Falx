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


class FalxException : public std::exception {
public:
    explicit FalxException(std::string message,
                           std::optional<ast::SourceLocation> location = std::nullopt,
                           std::shared_ptr<const FalxException> cause = nullptr)
        : m_message(std::move(message)), m_location(std::move(location)), m_cause(std::move(cause)) {}

    ~FalxException() override = default;

    [[nodiscard]] const char* what() const noexcept override { return m_message.c_str(); }


    void withLocation(const ast::SourceLocation& location) noexcept {
        if (!m_location.has_value()) {
            m_location = location;
        }
    }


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


template <typename E>
    requires std::derived_from<std::remove_cvref_t<E>, FalxException>
[[nodiscard]] std::remove_cvref_t<E> located(E&& exception, const ast::SourceLocation& location) {
    std::remove_cvref_t<E> result{std::forward<E>(exception)};
    result.withLocation(location);
    return result;
}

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
