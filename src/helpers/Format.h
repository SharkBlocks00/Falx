#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace falx::util {

/// Formats a double the way Falx prints numbers: shortest round-trip digits,
/// "1.0" for whole values, exponent form (1e+16, 1e-05) outside [1e-4, 1e16).
[[nodiscard]] std::string formatDouble(double value);

/// Repeats `text` `count` times (count <= 0 yields an empty string).
[[nodiscard]] std::string repeat(std::string_view text, std::int64_t count);

// --- UTF-8 helpers: Falx strings index and measure in code points, not bytes. ---

/// Number of code points in a UTF-8 string.
[[nodiscard]] std::size_t utf8Length(std::string_view text);

/// Splits a UTF-8 string into one string per code point.
[[nodiscard]] std::vector<std::string> utf8Split(std::string_view text);

/// Returns the code point at `index` (which must be in range) as its own string.
[[nodiscard]] std::string utf8At(std::string_view text, std::size_t index);

/// ASCII-only case conversion and trimming (matches Python for the ASCII range).
[[nodiscard]] std::string toLowerAscii(std::string_view text);
[[nodiscard]] std::string toUpperAscii(std::string_view text);
[[nodiscard]] std::string trimWhitespace(std::string_view text);

/// Non-overlapping replace of every `from` in `text`; an empty `from` inserts `to` between code points like Python.
[[nodiscard]] std::string replaceAll(std::string_view text, std::string_view from, std::string_view to);

/// Python-style str.split(separator) with a non-empty separator.
[[nodiscard]] std::vector<std::string> splitOn(std::string_view text, std::string_view separator);

} // namespace falx::util
