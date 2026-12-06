#pragma once

#include <iosfwd>
#include <utility>

#include "../runtime/ExecResult.h"
#include "../runtime/RuntimeFwd.h"
#include "SourceLocation.h"

namespace falx::ast {

class Statement {
public:
    explicit Statement(SourceLocation location) : m_location(std::move(location)) {}
    Statement(const Statement&) = delete;
    Statement& operator=(const Statement&) = delete;
    virtual ~Statement() = default;

    [[nodiscard]] const SourceLocation& getSourceLocation() const { return m_location; }

    virtual runtime::ExecResult execute(runtime::Interpreter& interpreter, const runtime::EnvPtr& environment) const = 0;

    virtual runtime::ExecResult executeTopLevel(runtime::Interpreter& interpreter, const runtime::EnvPtr& environment, const runtime::EnvPtr& /*exports*/) const {
        return execute(interpreter, environment);
    }

    virtual void print(std::ostream& os) const = 0;

private:
    SourceLocation m_location;
};

std::ostream& operator<<(std::ostream& os, const Statement& statement);

} // namespace falx::ast
