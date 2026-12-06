// Evaluation and printing of literal expressions.

#include <charconv>
#include <ostream>

#include "../../../runtime/objects/FalxArray.h"
#include "../../../runtime/objects/FalxBoolean.h"
#include "../../../runtime/objects/FalxMap.h"
#include "../../../runtime/objects/FalxNull.h"
#include "../../../runtime/objects/FalxNumber.h"
#include "../../../runtime/objects/FalxString.h"
#include "../../../runtime/objects/FalxTuple.h"
#include "ArrayLiteral.h"
#include "BooleanLiteral.h"
#include "MapLiteral.h"
#include "NullLiteral.h"
#include "NumberLiteral.h"
#include "StringLiteral.h"
#include "TupleLiteral.h"

namespace falx::ast {

using runtime::EnvPtr;
using runtime::Interpreter;
using runtime::ValuePtr;

namespace {
runtime::ValueList evaluateAll(const std::vector<std::shared_ptr<Expression>>& elements, Interpreter& interpreter, const EnvPtr& environment) {
    runtime::ValueList values;
    values.reserve(elements.size());
    for (const auto& element : elements) { values.push_back(element->evaluate(interpreter, environment)); }
    return values;
}

void printList(std::ostream& os, const std::vector<std::shared_ptr<Expression>>& elements) {
    for (std::size_t i = 0; i < elements.size(); ++i) {
        if (i > 0) { os << ", "; }
        os << *elements[i];
    }
}
} // namespace

// --- ArrayLiteral / TupleLiteral ---

ValuePtr ArrayLiteral::evaluate(Interpreter& interpreter, const EnvPtr& environment) const {
    return runtime::makeArray(evaluateAll(m_elements, interpreter, environment));
}
void ArrayLiteral::print(std::ostream& os) const { os << '['; printList(os, m_elements); os << ']'; }

ValuePtr TupleLiteral::evaluate(Interpreter& interpreter, const EnvPtr& environment) const {
    return runtime::makeTuple(evaluateAll(m_elements, interpreter, environment));
}
void TupleLiteral::print(std::ostream& os) const { os << '('; printList(os, m_elements); os << ')'; }

// --- MapLiteral ---

ValuePtr MapLiteral::evaluate(Interpreter& interpreter, const EnvPtr& environment) const {
    auto map = std::make_shared<runtime::FalxMap>();
    for (const auto& [key, expression] : m_values) {
        map->put(runtime::makeString(key), expression->evaluate(interpreter, environment));
    }
    return map;
}
void MapLiteral::print(std::ostream& os) const {
    os << '{';
    for (std::size_t i = 0; i < m_values.size(); ++i) {
        if (i > 0) { os << ", "; }
        os << m_values[i].first << ": " << *m_values[i].second;
    }
    os << '}';
}

// --- scalars ---

StringLiteral::StringLiteral(const tokens::Token& token) : Expression(token.getLocation()) {
    const auto literal = token.getLiteral();
    if (const auto* text = std::get_if<std::string>(&literal)) { m_value = *text; }
}
ValuePtr StringLiteral::evaluate(Interpreter&, const EnvPtr&) const { return runtime::makeString(m_value); }
void StringLiteral::print(std::ostream& os) const { os << '"' << m_value << '"'; }

BooleanLiteral::BooleanLiteral(const tokens::Token& token)
    : Expression(token.getLocation()), m_value(token.getLexeme() == "true") {}
ValuePtr BooleanLiteral::evaluate(Interpreter&, const EnvPtr&) const { return runtime::makeBoolean(m_value); }
void BooleanLiteral::print(std::ostream& os) const { os << (m_value ? "true" : "false"); }

ValuePtr NullLiteral::evaluate(Interpreter&, const EnvPtr&) const { return runtime::makeNull(); }
void NullLiteral::print(std::ostream& os) const { os << "null"; }

NumberLiteral::NumberLiteral(const tokens::Token& token) : Expression(token.getLocation()), m_value(std::int64_t{0}) {
    const std::string& lexeme = token.getLexeme();
    if (lexeme.find('.') == std::string::npos) {
        std::int64_t integer = 0;
        const auto [end, error] = std::from_chars(lexeme.data(), lexeme.data() + lexeme.size(), integer);
        if (error == std::errc{} && end == lexeme.data() + lexeme.size()) {
            m_value = integer;
            return;
        }
        // too large for 64 bits: fall back to a double
    }
    double real = 0.0;
    std::from_chars(lexeme.data(), lexeme.data() + lexeme.size(), real);
    m_value = real;
}
ValuePtr NumberLiteral::evaluate(Interpreter&, const EnvPtr&) const { return runtime::makeNumber(m_value); }
void NumberLiteral::print(std::ostream& os) const { os << runtime::FalxNumber(m_value).asString(); }

} // namespace falx::ast
