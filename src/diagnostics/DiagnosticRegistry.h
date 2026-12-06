#pragma once

#include <string_view>
#include <typeinfo>
#include <vector>

#include "DiagnosticDefinition.h"

namespace falx::diagnostics {


class DiagnosticRegistry {
public:
    [[nodiscard]] static const DiagnosticDefinition* find(const std::type_info& type);

    template <typename T>
    [[nodiscard]] static const DiagnosticDefinition* find() { return find(typeid(T)); }

    [[nodiscard]] static const DiagnosticDefinition* findByName(std::string_view name);

    [[nodiscard]] static std::vector<const DiagnosticDefinition*> allDefinitions();
};

} // namespace falx::diagnostics
