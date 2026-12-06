#include <string_view>
#include "Lexer.h"

#include <cctype>

#include "../diagnostics/exceptions/LexerExceptions.h"

namespace falx::lexer {

using tokens::TokenKind;

namespace {

bool isAsciiDigit(const char c) { return c >= '0' && c <= '9'; }
bool isAsciiLetter(const char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
bool isNonAscii(const char c) { return static_cast<unsigned char>(c) >= 0x80; }

/// Decodes the UTF-8 code point at the start of `text` (invalid input gives U+FFFD).
char32_t decodeCodePoint(const std::string_view text) {
    if (text.empty()) { return 0; }
    const auto b0 = static_cast<unsigned char>(text[0]);
    std::size_t length = 1;
    char32_t cp = b0;
    if (b0 >= 0xF0) { length = 4; cp = b0 & 0x07; }
    else if (b0 >= 0xE0) { length = 3; cp = b0 & 0x0F; }
    else if (b0 >= 0xC0) { length = 2; cp = b0 & 0x1F; }
    else if (b0 >= 0x80) { return 0xFFFD; }
    if (text.size() < length) { return 0xFFFD; }
    for (std::size_t i = 1; i < length; ++i) { cp = (cp << 6) | (static_cast<unsigned char>(text[i]) & 0x3F); }
    return cp;
}

/// An approximation of Python's str.isalpha() without a Unicode database: exact for Latin-1, and for everything above
/// it treats every character as a letter except the common symbol, punctuation, number-form and emoji blocks.
bool isLetterCodePoint(const char32_t cp) {
    if (cp < 0x80) { return (cp >= 'a' && cp <= 'z') || (cp >= 'A' && cp <= 'Z'); }
    if (cp < 0x100) { return cp == 0xAA || cp == 0xB5 || cp == 0xBA || (cp >= 0xC0 && cp != 0xD7 && cp != 0xF7); }
    if (cp >= 0x2000 && cp <= 0x2BFF) { return false; }   // punctuation, super/subscripts, symbols, arrows, maths, box drawing
    if (cp >= 0x2150 && cp <= 0x218F) { return false; }           // number forms
    if (cp >= 0x3000 && cp <= 0x303F) { return false; }           // CJK punctuation
    if (cp >= 0xFE00 && cp <= 0xFE0F) { return false; }           // variation selectors
    if (cp >= 0x1F000 && cp <= 0x1FFFF) { return false; }         // emoji and pictographs
    return true;
}

} // namespace

const std::map<std::string, TokenKind>& Lexer::keywords() {
    static const std::map<std::string, TokenKind> table = {
        {"let", TokenKind::LET},           {"const", TokenKind::CONST},   {"if", TokenKind::IF},
        {"else", TokenKind::ELSE},         {"elseif", TokenKind::ELSEIF}, {"while", TokenKind::WHILE},
        {"foreach", TokenKind::FOREACH},   {"return", TokenKind::RETURN}, {"break", TokenKind::BREAK},
        {"continue", TokenKind::CONTINUE}, {"define", TokenKind::DEFINE}, {"func", TokenKind::FUNC},
        {"struct", TokenKind::STRUCT},     {"null", TokenKind::NULL_LITERAL}, {"throw", TokenKind::THROW},
        {"export", TokenKind::EXPORT},
    };
    return table;
}

Lexer::Lexer(std::string source, std::string filename) : m_source(std::move(source)), m_filename(std::move(filename)) {}

std::vector<tokens::Token> Lexer::lex() {
    while (!isAtEnd()) {
        m_start = m_current;
        scanToken();
    }
    m_tokens.emplace_back(TokenKind::END_OF_FILE, "", std::monostate{}, here(m_column));
    return m_tokens;
}

void Lexer::scanToken() {
    m_startColumn = m_column;
    const std::string text = advance();
    const char c = text[0];

    switch (c) {
        case ' ': case '\r': case '\t': return;
        case '\n': ++m_line; m_column = 1; return;

        case '(': addToken(TokenKind::LEFT_PAREN); return;
        case ')': addToken(TokenKind::RIGHT_PAREN); return;
        case '[': addToken(TokenKind::LEFT_BRACKET); return;
        case ']': addToken(TokenKind::RIGHT_BRACKET); return;
        case '{': addToken(TokenKind::LEFT_BRACE); return;
        case '}': addToken(TokenKind::RIGHT_BRACE); return;
        case ',': addToken(TokenKind::COMMA); return;
        case '.': addToken(TokenKind::DOT); return;
        case ':': addToken(TokenKind::COLON); return;
        case ';': addToken(TokenKind::SEMICOLON); return;

        case '%': addToken(match('=') ? TokenKind::PERCENT_EQUAL : TokenKind::PERCENT); return;
        case '!': addToken(match('=') ? TokenKind::BANG_EQUAL : TokenKind::BANG); return;
        case '=': addToken(match('=') ? TokenKind::EQUAL_EQUAL : TokenKind::EQUAL); return;
        case '>': addToken(match('=') ? TokenKind::GREATER_EQUAL : TokenKind::GREATER); return;
        case '<': addToken(match('=') ? TokenKind::LESS_EQUAL : TokenKind::LESS); return;

        case '+':
            if (match('=')) { addToken(TokenKind::PLUS_EQUAL); }
            else if (match('+')) { addToken(TokenKind::PLUS_PLUS); }
            else { addToken(TokenKind::PLUS); }
            return;
        case '-':
            if (match('-')) { addToken(TokenKind::MINUS_MINUS); }
            else if (match('=')) { addToken(TokenKind::MINUS_EQUAL); }
            else if (match('>')) { addToken(TokenKind::ARROW); }
            else { addToken(TokenKind::MINUS); }
            return;
        case '*':
            if (match('*')) { addToken(TokenKind::STAR_STAR); }
            else if (match('=')) { addToken(TokenKind::STAR_EQUAL); }
            else { addToken(TokenKind::STAR); }
            return;
        case '/':
            if (match('/')) {
                while (!isAtEnd() && peek() != '\n') { advance(); } // comment
            } else if (match('=')) {
                addToken(TokenKind::SLASH_EQUAL);
            } else {
                addToken(TokenKind::SLASH);
            }
            return;
        case '|': addToken(match('|') ? TokenKind::OR : TokenKind::PIPE); return;
        case '&':
            if (match('&')) { addToken(TokenKind::AND); return; }
            throw diagnostics::InvalidCharacterException("Expected '&&', found '&'.", here(m_column - 1));
        case '?':
            if (match('?')) { addToken(TokenKind::QUESTION_QUESTION); }
            else if (match('.')) { addToken(TokenKind::QUESTION_DOT); }
            else { addToken(TokenKind::QUESTION); }
            return;
        case '"': string(); return;
        default: break;
    }

    if (isAsciiDigit(c)) { number(); }
    else if (isAsciiLetter(c) || (isNonAscii(c) && isLetterCodePoint(decodeCodePoint(text)))) { identifier(); }
    else { throw diagnostics::InvalidCharacterException("Invalid character '" + text + "'.", here(m_column - 1)); }
}

void Lexer::string() {
    std::string value;
    m_startColumn = m_column;

    if (isAtEnd()) { throw diagnostics::UnterminatedStringException(here(m_column - 1)); }

    while (!isAtEnd()) {
        const char c = peek();

        if (c == '"') {
            advance();
            addToken(TokenKind::STRING, value);
            return;
        }
        if (c == '\n') { // strings may span lines
            ++m_line;
            m_column = 1;
            value += advance();
            continue;
        }
        if (c == '\\') {
            advance();
            const std::string escaped = advance();
            if (escaped == "n") { value += '\n'; }
            else if (escaped == "t") { value += '\t'; }
            else if (escaped == "r") { value += '\r'; }
            else if (escaped == "f") { value += '\f'; }
            else if (escaped == "b") { value += '\b'; }
            else if (escaped == "\"") { value += '"'; }
            else if (escaped == "\\") { value += '\\'; }
            else {
                throw diagnostics::InvalidEscapeSequenceException("Invalid escape character: " + escaped, here(m_column - 1));
            }
        } else {
            value += advance();
        }
        if (isAtEnd()) { throw diagnostics::UnterminatedStringException(here(m_column - 1)); }
    }
}

void Lexer::number() {
    while (!isAtEnd() && isAsciiDigit(peek())) { advance(); }

    if (peek() == '.' && isAsciiDigit(peekNext())) {
        advance();
        while (!isAtEnd() && isAsciiDigit(peek())) { advance(); }
    }

    const std::string text = m_source.substr(m_start, m_current - m_start);
    addToken(TokenKind::NUMBER, std::stod(text));
}

void Lexer::identifier() {
    while (!isAtEnd() && (isAsciiLetter(peek()) || isAsciiDigit(peek()) || peek() == '_' ||
                          (isNonAscii(peek()) && isLetterCodePoint(decodeCodePoint(std::string_view(m_source).substr(m_current)))))) { advance(); }

    const std::string value = m_source.substr(m_start, m_current - m_start);
    if (value == "true" || value == "false") {
        addToken(TokenKind::BOOLEAN, value == "true");
        return;
    }
    const auto keyword = keywords().find(value);
    addToken(keyword != keywords().end() ? keyword->second : TokenKind::IDENTIFIER, value);
}

bool Lexer::match(const char expected) {
    if (isAtEnd() || peek() != expected) { return false; }
    advance();
    return true;
}

void Lexer::addToken(const TokenKind kind, const tokens::Literal& literal) {
    m_tokens.emplace_back(kind, m_source.substr(m_start, m_current - m_start), literal, here(m_startColumn));
}

char Lexer::peek() const { return isAtEnd() ? '\0' : m_source[m_current]; }

char Lexer::peekNext() const { return m_current + 1 < m_source.size() ? m_source[m_current + 1] : '\0'; }

std::string Lexer::advance() {
    if (isAtEnd()) { return std::string(1, '\0'); }
    const auto lead = static_cast<unsigned char>(m_source[m_current]);
    const std::size_t length = lead >= 0xF0 ? 4 : lead >= 0xE0 ? 3 : lead >= 0xC0 ? 2 : 1;
    std::string text = m_source.substr(m_current, length);
    m_current += text.size();
    ++m_column;
    return text;
}

} // namespace falx::lexer
