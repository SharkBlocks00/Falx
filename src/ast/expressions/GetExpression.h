#pragma once

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../Expression.h"

namespace falx::ast {

class GetExpression final : public Expression {
public:
    GetExpression(SourceLocation location, std::shared_ptr<Expression> object, std::string property, bool optional = false)
        : Expression(std::move(location)), m_object(std::move(object)), m_property(std::move(property)), m_optional(optional) {}

    [[nodiscard]] const std::shared_ptr<Expression>& getObject() const {
        return m_object;
    }
    [[nodiscard]] const std::string& getProperty() const {
        return m_property;
    }
    [[nodiscard]] bool isOptional() const {
        return m_optional;
    }

    [[nodiscard]] runtime::ValuePtr evaluate(runtime::Interpreter& interpreter, const runtime::EnvPtr& environment) const override;
    void print(std::ostream& os) const override;

private:
    std::shared_ptr<Expression> m_object;
    std::string m_property;
    bool m_optional;
};

} // namespace falx::ast
