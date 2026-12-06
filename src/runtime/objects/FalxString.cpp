#include "FalxString.h"

#include <charconv>
#include <cmath>
#include <functional>
#include <system_error>

#include "../../diagnostics/exceptions/runtime/IndexExceptions.h"
#include "../../diagnostics/exceptions/runtime/OperationExceptions.h"
#include "../../helpers/Format.h"
#include "../methods/Methods.h"
#include "FalxBoolean.h"
#include "FalxNumber.h"

namespace falx::runtime {

using namespace diagnostics;

ValuePtr FalxString::get(const std::string& name) {
    if (name == "length") { return makeNumber(util::utf8Length(m_value)); }
    if (auto method = bindMethod(stringMethods(), shared_from_this(), name)) { return method; }
    return FalxValue::get(name);
}

ValuePtr FalxString::index(const ValuePtr& index) {
    const std::int64_t requested = index->asInt();
    const auto length = static_cast<std::int64_t>(util::utf8Length(m_value));
    if (requested < -length || requested >= length) {
        throw StringIndexInvalidException(requested, static_cast<std::size_t>(length));
    }
    const std::int64_t position = requested < 0 ? requested + length : requested;
    return makeString(util::utf8At(m_value, static_cast<std::size_t>(position)));
}

ValuePtr FalxString::add(const ValuePtr& other) {
    if (std::dynamic_pointer_cast<FalxString>(other) || std::dynamic_pointer_cast<FalxNumber>(other) ||
        std::dynamic_pointer_cast<FalxBoolean>(other)) {
        return makeString(m_value + other->asString());
    }
    return FalxValue::add(other);
}

ValueList FalxString::iterate() const {
    ValueList characters;
    for (std::string& character : util::utf8Split(m_value)) { characters.push_back(makeString(std::move(character))); }
    return characters;
}

bool FalxString::equalsValue(const ValuePtr& other) const {
    const auto text = std::dynamic_pointer_cast<const FalxString>(other);
    return text && text->m_value == m_value;
}

std::size_t FalxString::hash() const {
    return std::hash<std::string>{}(m_value);
}

std::int64_t FalxString::asInt() const {
    // Mirrors Python's int(): surrounding whitespace and a leading sign are allowed.
    const std::string text = util::trimWhitespace(m_value);
    std::int64_t result = 0;
    const char* begin = text.data();
    const char* end = begin + text.size();
    if (begin != end && *begin == '+') { ++begin; }
    const auto [pointer, error] = std::from_chars(begin, end, result);
    if (text.empty() || error != std::errc{} || pointer != end) {
        throw CannotConvertToTypeException(m_value, "int");
    }
    return result;
}

double FalxString::asDouble() const {
    const std::string text = util::trimWhitespace(m_value);
    double result = 0.0;
    const char* begin = text.data();
    const char* end = begin + text.size();
    if (begin != end && *begin == '+') { ++begin; }
    const auto [pointer, error] = std::from_chars(begin, end, result);
    if (text.empty() || error != std::errc{} || pointer != end) {
        throw CannotConvertToTypeException(m_value, "float");
    }
    return result;
}

bool FalxString::asBool() const {
    return util::toLowerAscii(m_value) == "true";
}

ValuePtr makeString(std::string value) { return std::make_shared<FalxString>(std::move(value)); }

} // namespace falx::runtime
