#pragma once

#include "../RuntimeFwd.h"

namespace falx::runtime {

/// Defines output, request, typeof, assert and require in the interpreter's global scope (as constants).
void registerBuiltins(Interpreter& interpreter);

} // namespace falx::runtime
