#pragma once

#include <string_view>
#include <typeinfo>
#include <vector>

#include "DiagnosticDefinition.h"

namespace falx::diagnostics {

/// Static metadata (code, severity, title, help, notes) for every exception class.
class DiagnosticRegistry {
public:
    /// Definition for the exact dynamic type `type`, or nullptr.
    [[nodiscard]] static const DiagnosticDefinition* find(const std::type_info& type);

    template <typename T>
    [[nodiscard]] static const DiagnosticDefinition* find() { return find(typeid(T)); }

    /// Definition for an exception class name such as "IndexInvalidException" ("Exception" is the base thrown type).
    [[nodiscard]] static const DiagnosticDefinition* findByName(std::string_view name);

    /// Every registered definition, in registration order.
    [[nodiscard]] static std::vector<const DiagnosticDefinition*> allDefinitions();
};

} // namespace falx::diagnostics
