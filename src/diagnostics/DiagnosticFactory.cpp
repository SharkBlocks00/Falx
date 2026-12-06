#include "DiagnosticFactory.h"

#include "DiagnosticRegistry.h"
#include "exceptions/runtime/FalxRuntimeException.h"

namespace falx::diagnostics {

namespace {

const DiagnosticDefinition* definitionFor(const FalxException& exception) {
    const DiagnosticDefinition* definition = nullptr;

    if (const auto* thrown = dynamic_cast<const ThrownException*>(&exception)) {
        definition = DiagnosticRegistry::findByName(thrown->typeName());
    }
    if (definition == nullptr) {
        definition = DiagnosticRegistry::find(typeid(exception));
    }
    return definition;
}

} // namespace

std::string exceptionName(const FalxException& exception) {
    const DiagnosticDefinition* definition = definitionFor(exception);
    return definition != nullptr ? definition->name : std::string{};
}

Diagnostic createDiagnostic(const FalxException& exception) {
    const DiagnosticDefinition* definition = definitionFor(exception);

    if (definition == nullptr) {
        return Diagnostic{DiagnosticCode::THROWN_EXCEPTION, DiagnosticSeverity::ERROR, exception.getMessage(), exception.getLocation(), {}, {}};
    }
    return Diagnostic{definition->code, definition->severity, exception.getMessage(), exception.getLocation(), definition->notes, definition->help};
}

} // namespace falx::diagnostics
