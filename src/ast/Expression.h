#pragma once

#include <iosfwd>
#include <memory>
#include <utility>

#include "../runtime/RuntimeFwd.h"
#include "SourceLocation.h"

namespace falx::ast {

/// Base class for everything that produces a value.
class Expression {
public:
    explicit Expression(SourceLocation location) : m_location(std::move(location)) {}
    Expression(const Expression&) = delete;
    Expression& operator=(const Expression&) = delete;
    virtual ~Expression() = default;

    [[nodiscard]] const SourceLocation& getLocation() const { return m_location; }

    /// Evaluates this expression in `environment`.
    [[nodiscard]] virtual runtime::ValuePtr evaluate(runtime::Interpreter& interpreter, const runtime::EnvPtr& environment) const = 0;

    /// Writes source-like text for diagnostics.
    virtual void print(std::ostream& os) const = 0;

private:
    SourceLocation m_location;
};

std::ostream& operator<<(std::ostream& os, const Expression& expression);

} // namespace falx::ast
