#pragma once

#include <iosfwd>
#include <utility>

#include "../runtime/ExecResult.h"
#include "../runtime/RuntimeFwd.h"
#include "SourceLocation.h"

namespace falx::ast {

/// Base class for everything that is executed for its effect.
class Statement {
public:
    explicit Statement(SourceLocation location) : m_location(std::move(location)) {}
    Statement(const Statement&) = delete;
    Statement& operator=(const Statement&) = delete;
    virtual ~Statement() = default;

    [[nodiscard]] const SourceLocation& getSourceLocation() const { return m_location; }

    /// Runs the statement. The result says whether control continues normally
    /// or leaves via `break`, `continue` or `return` (no C++ exceptions are used for these).
    virtual runtime::ExecResult execute(runtime::Interpreter& interpreter, const runtime::EnvPtr& environment) const = 0;

    /// Runs a top-level statement of a module. Declarations that are marked `export`
    /// also define their name in `exports`; everything else behaves like `execute`.
    virtual runtime::ExecResult executeTopLevel(runtime::Interpreter& interpreter, const runtime::EnvPtr& environment, const runtime::EnvPtr& /*exports*/) const {
        return execute(interpreter, environment);
    }

    virtual void print(std::ostream& os) const = 0;

private:
    SourceLocation m_location;
};

std::ostream& operator<<(std::ostream& os, const Statement& statement);

} // namespace falx::ast
