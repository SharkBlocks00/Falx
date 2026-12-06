#pragma once

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "../../ast/FieldDefinition.h"
#include "../RuntimeFwd.h"

namespace falx::runtime {

class UserFunction;

/// The shape of a struct as declared: its fields, its methods and the scope it was declared in.
struct StructDefinition {
    StructDefinition(std::string structName, std::vector<ast::FieldDefinition> structFields,
                     std::vector<std::pair<std::string, std::shared_ptr<UserFunction>>> structMethods, EnvPtr declaringScope)
        : name(std::move(structName)), fields(std::move(structFields)),
          methods(std::move(structMethods)), closure(std::move(declaringScope)) {}

    std::string name;
    std::vector<ast::FieldDefinition> fields;
    std::vector<std::pair<std::string, std::shared_ptr<UserFunction>>> methods;
    EnvPtr closure;
};

} // namespace falx::runtime
