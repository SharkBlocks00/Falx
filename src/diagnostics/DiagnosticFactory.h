#pragma once

#include <string>

#include "Diagnostic.h"
#include "exceptions/FalxException.h"

namespace falx::diagnostics {

/// Builds the printable diagnostic for `exception` from its registry definition.
/// Exceptions without a registered definition still produce a generic error diagnostic.
[[nodiscard]] Diagnostic createDiagnostic(const FalxException& exception);

/// The registered class name of `exception` ("DivisionByZeroException", ...), or "" if it has none.
/// A script-thrown exception reports the name of the type it was created from.
[[nodiscard]] std::string exceptionName(const FalxException& exception);

} // namespace falx::diagnostics
