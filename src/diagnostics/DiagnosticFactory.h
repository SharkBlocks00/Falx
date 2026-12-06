#pragma once

#include <string>

#include "Diagnostic.h"
#include "exceptions/FalxException.h"

namespace falx::diagnostics {

[[nodiscard]] Diagnostic createDiagnostic(const FalxException& exception);

[[nodiscard]] std::string exceptionName(const FalxException& exception);

} // namespace falx::diagnostics
