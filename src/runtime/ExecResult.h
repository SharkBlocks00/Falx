#pragma once

#include <utility>

#include "RuntimeFwd.h"

namespace falx::runtime {

/// How a statement finished. `break`, `continue` and `return` travel back up
/// through `execute` as values instead of being thrown as C++ exceptions.
enum class Completion { Normal, Break, Continue, Return };

struct ExecResult {
    Completion kind{Completion::Normal};
    ValuePtr value{}; // only meaningful for Completion::Return

    [[nodiscard]] bool isNormal() const { return kind == Completion::Normal; }

    [[nodiscard]] static ExecResult normal() { return {}; }
    [[nodiscard]] static ExecResult breakLoop() { return {Completion::Break, nullptr}; }
    [[nodiscard]] static ExecResult continueLoop() { return {Completion::Continue, nullptr}; }
    [[nodiscard]] static ExecResult returned(ValuePtr value) { return {Completion::Return, std::move(value)}; }
};

} // namespace falx::runtime
