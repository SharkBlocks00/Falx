#pragma once

#include "../Statement.h"

namespace falx::ast {

class BreakStatement final : public Statement {
public:
    explicit BreakStatement(SourceLocation location) : Statement(std::move(location)) {}

    runtime::ExecResult execute(runtime::Interpreter&, const runtime::EnvPtr&) const override {
        return runtime::ExecResult::breakLoop();
    }
    void print(std::ostream& os) const override;
};

} // namespace falx::ast
