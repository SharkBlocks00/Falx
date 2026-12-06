#pragma once

#include <memory>
#include <string>
#include <tuple>
#include <utility>

#include "Expression.h"
#include "types/TypeExpression.h"

namespace falx::ast {

/// A function parameter: `name`, optionally `: type` and `= default`.
class ParameterDefinition {
public:
    explicit ParameterDefinition(std::string name, std::shared_ptr<Expression> defaultValue = nullptr, TypeExpressionPtr typeAnnotation = nullptr)
        : m_name(std::move(name)), m_defaultValue(std::move(defaultValue)), m_typeAnnotation(std::move(typeAnnotation)) {}

    [[nodiscard]] const std::string& getName() const { return m_name; }
    [[nodiscard]] const std::shared_ptr<Expression>& getDefaultValue() const { return m_defaultValue; }
    [[nodiscard]] const TypeExpressionPtr& getTypeAnnotation() const { return m_typeAnnotation; }
    [[nodiscard]] auto astChildren() const { return std::tie(m_defaultValue); }

private:
    std::string m_name;
    std::shared_ptr<Expression> m_defaultValue;
    TypeExpressionPtr m_typeAnnotation;
};

} // namespace falx::ast
