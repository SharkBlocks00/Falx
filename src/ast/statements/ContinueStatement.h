#pragma once

#include "../Statement.h"

namespace falx::ast {

class ContinueStatement final : public Statement {
public:
    explicit ContinueStatement(SourceLocation location) : Statement(std::move(location)) {}

    runtime::ExecResult execute(runtime::Interpreter&, const runtime::EnvPtr&) const override {
        return runtime::ExecResult::continueLoop();
    }
    void print(std::ostream& os) const override;
};

} // namespace falx::ast
