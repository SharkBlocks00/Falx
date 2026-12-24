#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "FalxException.h"


namespace falx::diagnostics {

class FalxLexerException : public FalxException {
public:
    using FalxException::FalxException;
};

class InvalidCharacterException : public FalxLexerException {
public:
    using FalxLexerException::FalxLexerException;
};

class InvalidEscapeSequenceException : public FalxLexerException {
public:
    using FalxLexerException::FalxLexerException;
};

class UnterminatedStringException : public FalxLexerException {
public:
    explicit UnterminatedStringException(const std::optional<ast::SourceLocation> &location = std::nullopt)
        : FalxLexerException("Unterminated string.", location) {}
};

} // namespace falx::diagnostics
