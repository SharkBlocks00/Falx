#include "Format.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstring>

namespace falx::util {

std::string formatDouble(const double value) {
    if (std::isnan(value)) { return "nan"; }
    if (std::isinf(value)) { return value < 0 ? "-inf" : "inf"; }
    if (value == 0.0) { return std::signbit(value) ? "-0.0" : "0.0"; }

    // Shortest digits that round-trip, in scientific form: d.ddde[+-]xx
    std::array<char, 64> buffer{};
    const auto result = std::to_chars(buffer.data(), buffer.data() + buffer.size(), value, std::chars_format::scientific);
    const std::string sci(buffer.data(), result.ptr);

    const std::size_t ePos = sci.find('e');
    std::string mantissa = sci.substr(0, ePos);
    const int exponent = std::stoi(sci.substr(ePos + 1));

    const bool negative = mantissa.front() == '-';
    if (negative) { mantissa.erase(0, 1); }

    std::string digits;
    for (const char c : mantissa) {
        if (c != '.') { digits.push_back(c); }
    }

    std::string out;
    if (exponent >= -4 && exponent < 16) {
        if (exponent >= 0) {
            const auto integerDigits = static_cast<std::size_t>(exponent) + 1;
            if (digits.size() <= integerDigits) {
                out = digits + std::string(integerDigits - digits.size(), '0') + ".0";
            } else {
                out = digits.substr(0, integerDigits) + "." + digits.substr(integerDigits);
            }
        } else {
            out = "0." + std::string(static_cast<std::size_t>(-exponent - 1), '0') + digits;
        }
    } else {
        out = digits.substr(0, 1);
        if (digits.size() > 1) { out += "." + digits.substr(1); }
        const int absExp = std::abs(exponent);
        out += exponent < 0 ? "e-" : "e+";
        if (absExp < 10) { out += "0"; }
        out += std::to_string(absExp);
    }

    return negative ? "-" + out : out;
}

std::string repeat(const std::string_view text, const std::int64_t count) {
    std::string result;
    if (count <= 0) { return result; }
    result.reserve(text.size() * static_cast<std::size_t>(count));
    for (std::int64_t i = 0; i < count; ++i) { result.append(text); }
    return result;
}

namespace {
std::size_t sequenceLength(const unsigned char lead) {
    if (lead < 0x80) { return 1; }
    if ((lead >> 5) == 0x6) { return 2; }
    if ((lead >> 4) == 0xE) { return 3; }
    if ((lead >> 3) == 0x1E) { return 4; }
    return 1; // stray continuation / invalid byte: treat as its own character
}
} // namespace

std::size_t utf8Length(const std::string_view text) {
    std::size_t count = 0;
    for (std::size_t i = 0; i < text.size(); i += sequenceLength(static_cast<unsigned char>(text[i]))) { ++count; }
    return count;
}

std::vector<std::string> utf8Split(const std::string_view text) {
    std::vector<std::string> parts;
    for (std::size_t i = 0; i < text.size();) {
        const std::size_t length = std::min(sequenceLength(static_cast<unsigned char>(text[i])), text.size() - i);
        parts.emplace_back(text.substr(i, length));
        i += length;
    }
    return parts;
}

std::string utf8At(const std::string_view text, const std::size_t index) {
    std::size_t count = 0;
    for (std::size_t i = 0; i < text.size();) {
        const std::size_t length = std::min(sequenceLength(static_cast<unsigned char>(text[i])), text.size() - i);
        if (count == index) { return std::string(text.substr(i, length)); }
        i += length;
        ++count;
    }
    return {};
}

std::string toLowerAscii(const std::string_view text) {
    std::string result(text);
    for (char& c : result) { if (c >= 'A' && c <= 'Z') { c = static_cast<char>(c - 'A' + 'a'); } }
    return result;
}

std::string toUpperAscii(const std::string_view text) {
    std::string result(text);
    for (char& c : result) { if (c >= 'a' && c <= 'z') { c = static_cast<char>(c - 'a' + 'A'); } }
    return result;
}

std::string trimWhitespace(const std::string_view text) {
    constexpr std::string_view whitespace = " \t\n\r\f\v";
    const std::size_t first = text.find_first_not_of(whitespace);
    if (first == std::string_view::npos) { return {}; }
    const std::size_t last = text.find_last_not_of(whitespace);
    return std::string(text.substr(first, last - first + 1));
}

std::string replaceAll(const std::string_view text, const std::string_view from, const std::string_view to) {
    if (from.empty()) {
        std::string result(to);
        for (const std::string& part : utf8Split(text)) { result += part; result.append(to); }
        return result;
    }

    std::string result;
    std::size_t position = 0;
    while (true) {
        const std::size_t found = text.find(from, position);
        if (found == std::string_view::npos) { break; }
        result.append(text.substr(position, found - position));
        result.append(to);
        position = found + from.size();
    }
    result.append(text.substr(position));
    return result;
}

std::vector<std::string> splitOn(const std::string_view text, const std::string_view separator) {
    std::vector<std::string> parts;
    std::size_t position = 0;
    while (true) {
        const std::size_t found = text.find(separator, position);
        if (found == std::string_view::npos) {
            parts.emplace_back(text.substr(position));
            return parts;
        }
        parts.emplace_back(text.substr(position, found - position));
        position = found + separator.size();
    }
}

} // namespace falx::util
