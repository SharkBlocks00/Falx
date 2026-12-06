#include "FalxNumber.h"

#include <cmath>
#include <limits>

#include "../../diagnostics/exceptions/runtime/OperationExceptions.h"
#include "../../helpers/Format.h"
#include "FalxString.h"

namespace falx::runtime {

using diagnostics::DivisionByZeroException;

namespace {

constexpr std::int64_t kMax = std::numeric_limits<std::int64_t>::max();
constexpr std::int64_t kMin = std::numeric_limits<std::int64_t>::min();

bool bothIntegers(const Number& a, const Number& b) {
    return std::holds_alternative<std::int64_t>(a) && std::holds_alternative<std::int64_t>(b);
}

bool addOverflows(const std::int64_t a, const std::int64_t b) {
    return (b > 0 && a > kMax - b) || (b < 0 && a < kMin - b);
}

bool subtractOverflows(const std::int64_t a, const std::int64_t b) {
    return (b < 0 && a > kMax + b) || (b > 0 && a < kMin + b);
}

bool multiplyOverflows(const std::int64_t a, const std::int64_t b) {
    if (a == 0 || b == 0) { return false; }
    if (a > 0) {
        return b > 0 ? a > kMax / b : b < kMin / a;
    }
    return b > 0 ? a < kMin / b : b < kMax / a;
}

} // namespace

Number FalxNumber::addNumbers(const Number& a, const Number& b) {
    if (bothIntegers(a, b)) {
        const auto x = std::get<std::int64_t>(a), y = std::get<std::int64_t>(b);
        if (!addOverflows(x, y)) { return x + y; }
    }

    return toDouble(a) + toDouble(b);
}

Number FalxNumber::subtractNumbers(const Number& a, const Number& b) {
    if (bothIntegers(a, b)) {
        const auto x = std::get<std::int64_t>(a), y = std::get<std::int64_t>(b);
        if (!subtractOverflows(x, y)) { return x - y; }
    }

    return toDouble(a) - toDouble(b);
}

Number FalxNumber::multiplyNumbers(const Number& a, const Number& b) {
    if (bothIntegers(a, b)) {
        const auto x = std::get<std::int64_t>(a), y = std::get<std::int64_t>(b);
        if (!multiplyOverflows(x, y)) { return x * y; }
    }

    return toDouble(a) * toDouble(b);
}

Number FalxNumber::divideNumbers(const Number& a, const Number& b) {
    if (toDouble(b) == 0.0) { throw DivisionByZeroException{}; }
    if (bothIntegers(a, b)) {
        const auto x = std::get<std::int64_t>(a), y = std::get<std::int64_t>(b);
        if (!(x == kMin && y == -1)) { return x / y; } // C++ integer division truncates toward zero
    }

    return toDouble(a) / toDouble(b);
}

Number FalxNumber::moduloNumbers(const Number& a, const Number& b) {
    if (toDouble(b) == 0.0) { throw DivisionByZeroException{}; }
    if (bothIntegers(a, b)) {
        const auto x = std::get<std::int64_t>(a), y = std::get<std::int64_t>(b);
        if (y == -1) { return std::int64_t{0}; } // avoids kMin % -1 overflow
        return x % y;
    }

    return std::fmod(toDouble(a), toDouble(b));
}

ValuePtr FalxNumber::add(const ValuePtr& other) {
    if (const auto text = std::dynamic_pointer_cast<FalxString>(other)) {
        return makeString(asString() + text->asString());
    }
    if (const auto number = std::dynamic_pointer_cast<FalxNumber>(other)) {
        return makeNumber(addNumbers(m_value, number->m_value));
    }

    return FalxValue::add(other);
}

ValuePtr FalxNumber::minus(const ValuePtr& other) {
    if (const auto number = std::dynamic_pointer_cast<FalxNumber>(other)) {
        return makeNumber(subtractNumbers(m_value, number->m_value));
    }

    return FalxValue::minus(other);
}

ValuePtr FalxNumber::multiply(const ValuePtr& other) {
    if (const auto number = std::dynamic_pointer_cast<FalxNumber>(other)) {
        return makeNumber(multiplyNumbers(m_value, number->m_value));
    }
    if (const auto text = std::dynamic_pointer_cast<FalxString>(other)) {
        return makeString(util::repeat(text->value(), asInt()));
    }

    return FalxValue::multiply(other);
}

ValuePtr FalxNumber::divide(const ValuePtr& other) {
    if (const auto number = std::dynamic_pointer_cast<FalxNumber>(other)) {
        return makeNumber(divideNumbers(m_value, number->m_value));
    }

    return FalxValue::divide(other);
}

ValuePtr FalxNumber::modulo(const ValuePtr& other) {
    if (const auto number = std::dynamic_pointer_cast<FalxNumber>(other)) {
        return makeNumber(moduloNumbers(m_value, number->m_value));
    }

    return FalxValue::modulo(other);
}

int FalxNumber::compareTo(const ValuePtr& other) {
    const Number rhs = other->asNumber();
    if (bothIntegers(m_value, rhs)) {
        const auto x = std::get<std::int64_t>(m_value), y = std::get<std::int64_t>(rhs);
        return x < y ? -1 : (y < x ? 1 : 0);
    }

    const double a = asDouble(), b = toDouble(rhs);
    return a < b ? -1 : (b < a ? 1 : 0);
}

bool FalxNumber::equalsValue(const ValuePtr& other) const {
    const auto number = std::dynamic_pointer_cast<const FalxNumber>(other);
    if (!number) {
        return false;
    }
    const Number& rhs = number->m_value;
    if (bothIntegers(m_value, rhs)) {
        return std::get<std::int64_t>(m_value) == std::get<std::int64_t>(rhs);
    }
    const auto exactly = [](const std::int64_t i, const double d) {
        return d >= -9223372036854775808.0 && d < 9223372036854775808.0 &&
               std::trunc(d) == d && static_cast<std::int64_t>(d) == i;
    };

    if (std::holds_alternative<std::int64_t>(m_value)) {
        return exactly(std::get<std::int64_t>(m_value), std::get<double>(rhs));
    }
    if (std::holds_alternative<std::int64_t>(rhs)) {
        return exactly(std::get<std::int64_t>(rhs), std::get<double>(m_value));
    }

    return std::get<double>(m_value) == std::get<double>(rhs);
}

std::size_t FalxNumber::hash() const {
    if (const auto* integer = std::get_if<std::int64_t>(&m_value)) {
        return std::hash<std::int64_t>{}(*integer);
    }
    const double d = std::get<double>(m_value);

    if (std::trunc(d) == d && d >= -9223372036854775808.0 && d < 9223372036854775808.0) {
        return std::hash<std::int64_t>{}(static_cast<std::int64_t>(d));
    }

    return std::hash<double>{}(d);
}

std::string FalxNumber::asString() const {
    if (const auto* integer = std::get_if<std::int64_t>(&m_value)) {
        return std::to_string(*integer);
    }
    return util::formatDouble(std::get<double>(m_value));
}

std::int64_t FalxNumber::asInt() const {
    if (const auto* integer = std::get_if<std::int64_t>(&m_value)) {
        return *integer;
    }

    const double d = std::get<double>(m_value);

    if (std::isnan(d)) {
        return 0;
    }
    if (d >= 9223372036854775808.0) {
        return kMax;
    }
    if (d <= -9223372036854775808.0) {
        return kMin;
    }
    return static_cast<std::int64_t>(d);
}

double FalxNumber::asDouble() const {
    return toDouble(m_value);
}

ValuePtr makeNumber(const std::int64_t value) {
    return std::make_shared<FalxNumber>(value);
}
ValuePtr makeNumber(const double value) {
    return std::make_shared<FalxNumber>(value);
}
ValuePtr makeNumber(const Number& value) {
    return std::make_shared<FalxNumber>(value);
}
ValuePtr makeNumber(const int value) {
    return std::make_shared<FalxNumber>(static_cast<std::int64_t>(value));
}
ValuePtr makeNumber(const std::size_t value) {
    return std::make_shared<FalxNumber>(static_cast<std::int64_t>(value));
}

} // namespace falx::runtime
