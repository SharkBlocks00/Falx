#pragma once

#include <string>
#include <utility>

#include "../../ast/SourceLocation.h"
#include "FalxValue.h"

namespace falx::runtime {

/// A value made by `std::exceptions` (e.g. `ValueError("bad")`). `throw` turns it into a ThrownException.
class FalxExceptionValue final : public FalxValue {
public:
    FalxExceptionValue(std::string typeName, std::string message) : m_typeName(std::move(typeName)), m_message(std::move(message)) {}

    [[nodiscard]] const std::string& typeName() const { return m_typeName; }
    [[nodiscard]] const std::string& message() const { return m_message; }

    [[nodiscard]] ValuePtr get(const std::string& name) override;
    [[nodiscard]] std::string getTypeName() const override { return m_typeName; }
    [[nodiscard]] std::string asString() const override { return m_typeName + ": " + m_message; }

    /// Throws the matching diagnostics::ThrownException located at `location`.
    [[noreturn]] void raise(const ast::SourceLocation& location) const;

private:
    std::string m_typeName;
    std::string m_message;
};

} // namespace falx::runtime
