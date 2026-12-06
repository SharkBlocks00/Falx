#pragma once

#include <cstddef>
#include <map>
#include <string>
#include <vector>

#include "../tokens/Token.h"

namespace falx::lexer {

/// Turns source text into tokens. Lines and columns are counted in Unicode code points (the source is UTF-8).
class Lexer {
public:
    explicit Lexer(std::string source, std::string filename = "");

    /// Throws InvalidCharacterException, InvalidEscapeSequenceException or UnterminatedStringException.
    [[nodiscard]] std::vector<tokens::Token> lex();

private:
    void scanToken();
    void string();
    void number();
    void identifier();

    [[nodiscard]] bool match(char expected);
    void addToken(tokens::TokenKind kind) { addToken(kind, std::monostate{}); }
    void addToken(tokens::TokenKind kind, const tokens::Literal& literal);

    [[nodiscard]] char peek() const;
    [[nodiscard]] char peekNext() const;
    /// Consumes one code point (all of its bytes) and returns it; returns "\0" at the end of the input.
    std::string advance();
    [[nodiscard]] bool isAtEnd() const { return m_current >= m_source.size(); }
    [[nodiscard]] ast::SourceLocation here(std::size_t column) const { return {m_filename, m_line, column}; }

    [[nodiscard]] static const std::map<std::string, tokens::TokenKind>& keywords();

    std::string m_source;
    std::string m_filename;
    std::size_t m_current{0};
    std::size_t m_start{0};
    std::size_t m_line{1};
    std::size_t m_column{1};
    std::size_t m_startColumn{0};
    std::vector<tokens::Token> m_tokens;
};

} // namespace falx::lexer
