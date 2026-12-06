#pragma once

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../Expression.h"

namespace falx::ast {

class IndexExpression final : public Expression {
public:
    IndexExpression(SourceLocation location, std::shared_ptr<Expression> object, std::shared_ptr<Expression> index, bool optional = false)
        : Expression(std::move(location)), m_object(std::move(object)), m_index(std::move(index)), m_optional(optional) {}

    [[nodiscard]] const std::shared_ptr<Expression>& getObject() const {
        return m_object;
    }
    [[nodiscard]] const std::shared_ptr<Expression>& getIndex() const {
        return m_index;
    }
    [[nodiscard]] bool isOptional() const {
        return m_optional;
    }

    [[nodiscard]] runtime::ValuePtr evaluate(runtime::Interpreter& interpreter, const runtime::EnvPtr& environment) const override;
    void print(std::ostream& os) const override;

private:
    std::shared_ptr<Expression> m_object;
    std::shared_ptr<Expression> m_index;
    bool m_optional;
};

} // namespace falx::ast
