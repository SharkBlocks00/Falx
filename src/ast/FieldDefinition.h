#pragma once

#include <memory>
#include <string>
#include <tuple>
#include <utility>

#include "Expression.h"
#include "SourceLocation.h"
#include "types/TypeExpression.h"

namespace falx::ast {

/// A struct field: `name`, optionally `: type` and `= default`.
class FieldDefinition {
public:
    FieldDefinition(std::string name, std::shared_ptr<Expression> defaultValue, TypeExpressionPtr typeAnnotation, SourceLocation location)
        : m_name(std::move(name)), m_defaultValue(std::move(defaultValue)), m_typeAnnotation(std::move(typeAnnotation)), m_location(std::move(location)) {}

    [[nodiscard]] const std::shared_ptr<Expression>& getDefaultValue() const { return m_defaultValue; }
    [[nodiscard]] const std::string& getName() const { return m_name; }
    [[nodiscard]] const TypeExpressionPtr& getTypeAnnotation() const { return m_typeAnnotation; }
    [[nodiscard]] const SourceLocation& getLocation() const { return m_location; }
    [[nodiscard]] auto astChildren() const { return std::tie(m_defaultValue); }

private:
    std::string m_name;
    std::shared_ptr<Expression> m_defaultValue;
    TypeExpressionPtr m_typeAnnotation;
    SourceLocation m_location;
};

} // namespace falx::ast
