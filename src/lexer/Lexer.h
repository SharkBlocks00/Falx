#pragma once

#include <cstddef>
#include <map>
#include <string>
#include <vector>

#include "../tokens/Token.h"

namespace falx::lexer {


class Lexer {
public:
    explicit Lexer(std::string source, std::string filename = "");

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
