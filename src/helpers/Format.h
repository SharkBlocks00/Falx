#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace falx::util {

[[nodiscard]] std::string formatDouble(double value);

[[nodiscard]] std::string repeat(std::string_view text, std::int64_t count);

[[nodiscard]] std::size_t utf8Length(std::string_view text);

[[nodiscard]] std::vector<std::string> utf8Split(std::string_view text);

[[nodiscard]] std::string utf8At(std::string_view text, std::size_t index);

[[nodiscard]] std::string toLowerAscii(std::string_view text);
[[nodiscard]] std::string toUpperAscii(std::string_view text);
[[nodiscard]] std::string trimWhitespace(std::string_view text);

[[nodiscard]] std::string replaceAll(std::string_view text, std::string_view from, std::string_view to);

[[nodiscard]] std::vector<std::string> splitOn(std::string_view text, std::string_view separator);

} // namespace falx::util
