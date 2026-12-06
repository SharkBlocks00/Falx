#pragma once

#include "FalxValue.h"

namespace falx::runtime {

class FalxNumber final : public FalxValue {
public:
    explicit FalxNumber(const std::int64_t value) : m_value(value) {}
    explicit FalxNumber(const double value) : m_value(value) {}
    explicit FalxNumber(const Number& value) : m_value(value) {}

    [[nodiscard]] const Number& value() const { return m_value; }
    [[nodiscard]] bool isInteger() const { return std::holds_alternative<std::int64_t>(m_value); }

    [[nodiscard]] ValuePtr add(const ValuePtr& other) override;
    [[nodiscard]] ValuePtr minus(const ValuePtr& other) override;
    [[nodiscard]] ValuePtr multiply(const ValuePtr& other) override;
    [[nodiscard]] ValuePtr divide(const ValuePtr& other) override;
    [[nodiscard]] ValuePtr modulo(const ValuePtr& other) override;
    [[nodiscard]] int compareTo(const ValuePtr& other) override;
    [[nodiscard]] bool equalsValue(const ValuePtr& other) const override;
    [[nodiscard]] bool isHashable() const override { return true; }
    [[nodiscard]] std::size_t hash() const override;

    [[nodiscard]] std::string getTypeName() const override { return "number"; }
    [[nodiscard]] std::string asString() const override;
    [[nodiscard]] Number asNumber() const override { return m_value; }
    [[nodiscard]] std::int64_t asInt() const override;
    [[nodiscard]] double asDouble() const override;

    // Arithmetic on raw numbers; integers stay integers unless they overflow.
    [[nodiscard]] static Number addNumbers(const Number& a, const Number& b);
    [[nodiscard]] static Number subtractNumbers(const Number& a, const Number& b);
    [[nodiscard]] static Number multiplyNumbers(const Number& a, const Number& b);
    /// Throws DivisionByZeroException when `b` is zero. Integer division truncates toward zero.
    [[nodiscard]] static Number divideNumbers(const Number& a, const Number& b);
    [[nodiscard]] static Number moduloNumbers(const Number& a, const Number& b);

private:
    Number m_value;
};

[[nodiscard]] ValuePtr makeNumber(std::int64_t value);
[[nodiscard]] ValuePtr makeNumber(double value);
[[nodiscard]] ValuePtr makeNumber(const Number& value);
/// Convenience for call sites passing `int`/`std::size_t`, which would otherwise be ambiguous.
[[nodiscard]] ValuePtr makeNumber(int value);
[[nodiscard]] ValuePtr makeNumber(std::size_t value);

[[nodiscard]] inline double toDouble(const Number& number) {
    return std::visit([](const auto& v) { return static_cast<double>(v); }, number);
}

} // namespace falx::runtime
