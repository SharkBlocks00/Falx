#pragma once

#include <iosfwd>
#include <memory>
#include <utility>

#include "../runtime/RuntimeFwd.h"
#include "SourceLocation.h"

namespace falx::ast {

class Expression {
public:
    explicit Expression(SourceLocation location) : m_location(std::move(location)) {}
    Expression(const Expression&) = delete;
    Expression& operator=(const Expression&) = delete;
    virtual ~Expression() = default;

    [[nodiscard]] const SourceLocation& getLocation() const { return m_location; }

    [[nodiscard]] virtual runtime::ValuePtr evaluate(runtime::Interpreter& interpreter, const runtime::EnvPtr& environment) const = 0;

    virtual void print(std::ostream& os) const = 0;

private:
    SourceLocation m_location;
};

std::ostream& operator<<(std::ostream& os, const Expression& expression);

} // namespace falx::ast
