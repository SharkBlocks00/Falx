#pragma once

#include <string>
#include <vector>

#include "DiagnosticSeverity.h"
#include "code/DiagnosticCode.hpp"

namespace falx::diagnostics {

/// The static description of a diagnostic.
struct DiagnosticDefinition final {
    DiagnosticCode code;
    DiagnosticSeverity severity;
    std::string name; // exception class name
    std::string title;
    std::vector<std::string> help;
    std::vector<std::string> notes;
};

} // namespace falx::diagnostics
