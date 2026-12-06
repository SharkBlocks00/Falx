// Execution and printing of all statement nodes.

#include <ostream>
#include <unordered_set>

#include "../../diagnostics/exceptions/AllExceptions.h"
#include "../../runtime/environment/Environment.h"
#include "../../runtime/functions/Callable.h"
#include "../../runtime/interpreter/Interpreter.h"
#include "../../runtime/objects/FalxBoolean.h"
#include "../../runtime/objects/FalxExceptionValue.h"
#include "../../runtime/objects/FalxIterable.h"
#include "../../runtime/objects/FalxNull.h"
#include "../../runtime/values/FalxStruct.h"
#include "../../runtime/values/StructDefinition.h"
#include "../expressions/DestructureAssignment.h"
#include "BlockStatement.h"
#include "BreakStatement.h"
#include "ContinueStatement.h"
#include "DestructureDeclaration.h"
#include "ExpressionStatement.h"
#include "ForeachStatement.h"
#include "FunctionDeclaration.h"
#include "IfStatement.h"
#include "ReturnStatement.h"
#include "StructDeclaration.h"
#include "ThrowStatement.h"
#include "VariableDeclaration.h"
#include "WhileStatement.h"

namespace falx::ast {

using namespace diagnostics;
using runtime::Completion;
using runtime::EnvPtr;
using runtime::ExecResult;
using runtime::Interpreter;

namespace {

/// Runs `body` in `scope`; stops at the first statement that does not complete normally.
ExecResult runBody(const std::vector<std::shared_ptr<Statement>>& body, Interpreter& interpreter, const EnvPtr& scope) {
    for (const auto& statement : body) {
        ExecResult result = statement->execute(interpreter, scope);
        if (!result.isNormal()) { return result; }
    }
    return ExecResult::normal();
}

void printBody(std::ostream& os, const std::vector<std::shared_ptr<Statement>>& body) {
    os << "{ ";
    for (const auto& statement : body) { os << *statement << "; "; }
    os << '}';
}

bool isTruthy(const runtime::ValuePtr& value) {
    const auto boolean = std::dynamic_pointer_cast<runtime::FalxBoolean>(value);
    return boolean && boolean->asBool();
}

} // namespace

// --- simple statements ---

ExecResult ExpressionStatement::execute(Interpreter& interpreter, const EnvPtr& environment) const {
    m_expression->evaluate(interpreter, environment);
    return ExecResult::normal();
}
void ExpressionStatement::print(std::ostream& os) const { os << *m_expression; }

void BreakStatement::print(std::ostream& os) const { os << "break"; }
void ContinueStatement::print(std::ostream& os) const { os << "continue"; }

ExecResult ReturnStatement::execute(Interpreter& interpreter, const EnvPtr& environment) const {
    return ExecResult::returned(m_value ? m_value->evaluate(interpreter, environment) : runtime::makeNull());
}
void ReturnStatement::print(std::ostream& os) const {
    os << "return";
    if (m_value) { os << ' ' << *m_value; }
}

ExecResult ThrowStatement::execute(Interpreter& interpreter, const EnvPtr& environment) const {
    const runtime::ValuePtr thrown = m_value->evaluate(interpreter, environment);
    if (const auto exception = std::dynamic_pointer_cast<runtime::FalxExceptionValue>(thrown)) {
        exception->raise(getSourceLocation());
    }
    throw ExpectedValueException("throw expects an Exception value", getSourceLocation());
}
void ThrowStatement::print(std::ostream& os) const { os << "throw " << *m_value; }

// --- blocks and control flow ---

ExecResult BlockStatement::execute(Interpreter& interpreter, const EnvPtr& environment) const {
    return runBody(m_statements, interpreter, runtime::Environment::create(environment));
}
void BlockStatement::print(std::ostream& os) const { printBody(os, m_statements); }

ExecResult IfStatement::execute(Interpreter& interpreter, const EnvPtr& environment) const {
    if (isTruthy(m_condition->evaluate(interpreter, environment))) {
        return runBody(m_statements, interpreter, runtime::Environment::create(environment));
    }
    if (m_elseBody) { return m_elseBody->execute(interpreter, environment); }
    return ExecResult::normal();
}
void IfStatement::print(std::ostream& os) const {
    os << "if " << *m_condition << ' ';
    printBody(os, m_statements);
    if (m_elseBody) { os << " else " << *m_elseBody; }
}

ExecResult WhileStatement::execute(Interpreter& interpreter, const EnvPtr& environment) const {
    while (true) {
        interpreter.checkCancelled();
        const bool keepGoing = withLocationOnError(getSourceLocation(), [&] { return m_condition->evaluate(interpreter, environment)->asBool(); });
        if (!keepGoing) { break; }

        ExecResult result = runBody(m_body, interpreter, runtime::Environment::create(environment));
        if (result.kind == Completion::Break) { break; }
        if (result.kind == Completion::Return) { return result; }
    }
    return ExecResult::normal();
}
void WhileStatement::print(std::ostream& os) const {
    os << "while " << *m_condition << ' ';
    printBody(os, m_body);
}

ExecResult ForeachStatement::execute(Interpreter& interpreter, const EnvPtr& environment) const {
    const runtime::ValuePtr value = m_iterable->evaluate(interpreter, environment);
    const auto iterable = std::dynamic_pointer_cast<runtime::FalxIterable>(value);
    if (!iterable) { throw ObjectNotIterableException(m_variable, getSourceLocation()); }

    for (const runtime::ValuePtr& element : iterable->iterate()) {
        interpreter.checkCancelled();
        const EnvPtr loopScope = runtime::Environment::create(environment);
        loopScope->define(m_variable, element, false);

        ExecResult result = runBody(m_body, interpreter, loopScope);
        if (result.kind == Completion::Break) { break; }
        if (result.kind == Completion::Return) { return result; }
    }
    return ExecResult::normal();
}
void ForeachStatement::print(std::ostream& os) const {
    os << "foreach " << m_variable << " in " << *m_iterable << ' ';
    printBody(os, m_body);
}

// --- declarations ---

ExecResult VariableDeclaration::execute(Interpreter& interpreter, const EnvPtr& environment) const {
    return executeTopLevel(interpreter, environment, nullptr);
}

ExecResult VariableDeclaration::executeTopLevel(Interpreter& interpreter, const EnvPtr& environment, const EnvPtr& exports) const {
    const runtime::ValuePtr value = m_initializer->evaluate(interpreter, environment);
    try {
        environment->define(m_name, value, m_mutable);
        if (exports && m_exported) { exports->define(m_name, value, m_mutable); }
    } catch (const VariableAlreadyExistsException&) {
        throw VariableAlreadyExistsException(m_name, getSourceLocation());
    } catch (FalxException& e) {
        e.withLocation(getSourceLocation());
        throw;
    }
    return ExecResult::normal();
}
void VariableDeclaration::print(std::ostream& os) const {
    os << (m_mutable ? "let " : "const ") << m_name << " = " << *m_initializer;
}

ExecResult DestructureDeclaration::execute(Interpreter& interpreter, const EnvPtr& environment) const {
    return executeTopLevel(interpreter, environment, nullptr);
}

ExecResult DestructureDeclaration::executeTopLevel(Interpreter& interpreter, const EnvPtr& environment, const EnvPtr& exports) const {
    const runtime::ValuePtr value = m_initializer->evaluate(interpreter, environment);
    const runtime::ValueList& elements = DestructureAssignment::unpack(value, m_targets.size(), getSourceLocation());

    std::unordered_set<std::string> seen;
    for (const auto& target : m_targets) {
        if (!seen.insert(target->getName()).second || environment->hasLocal(target->getName())) {
            throw VariableAlreadyExistsException(target->getName(), target->getLocation());
        }
    }
    for (std::size_t i = 0; i < m_targets.size(); ++i) {
        environment->define(m_targets[i]->getName(), elements[i], m_mutable);
        if (exports && m_exported) { exports->define(m_targets[i]->getName(), elements[i], m_mutable); }
    }
    return ExecResult::normal();
}
void DestructureDeclaration::print(std::ostream& os) const {
    os << (m_mutable ? "let (" : "const (");
    for (std::size_t i = 0; i < m_targets.size(); ++i) {
        if (i > 0) { os << ", "; }
        os << m_targets[i]->getName();
    }
    os << ") = " << *m_initializer;
}

FunctionDeclaration::FunctionDeclaration(SourceLocation location, std::string name, std::vector<ParameterDefinition> parameters,
                                         std::vector<std::shared_ptr<Statement>> body, const bool exported, TypeExpressionPtr returnType)
    : Statement(std::move(location)), m_name(std::move(name)),
      m_code(std::make_shared<const runtime::FunctionCode>(runtime::FunctionCode{std::move(parameters), std::move(body)})),
      m_exported(exported), m_returnType(std::move(returnType)) {}

std::shared_ptr<runtime::UserFunction> FunctionDeclaration::createFunction(const EnvPtr& environment) const {
    std::unordered_set<std::string> seen;
    for (const auto& parameter : m_code->parameters) {
        if (!seen.insert(parameter.getName()).second) {
            throw DuplicateParameterException(parameter.getName(), getSourceLocation());
        }
    }
    return std::make_shared<runtime::UserFunction>(m_code, environment);
}

ExecResult FunctionDeclaration::execute(Interpreter& interpreter, const EnvPtr& environment) const {
    return executeTopLevel(interpreter, environment, nullptr);
}

ExecResult FunctionDeclaration::executeTopLevel(Interpreter&, const EnvPtr& environment, const EnvPtr& exports) const {
    const auto function = createFunction(environment);
    try {
        environment->define(m_name, function, false);
        if (exports && m_exported) { exports->define(m_name, function, false); }
    } catch (const VariableAlreadyExistsException&) {
        const runtime::ValuePtr existing = environment->getLocal(m_name);
        if (std::dynamic_pointer_cast<runtime::UserFunction>(existing) || std::dynamic_pointer_cast<runtime::NativeFunction>(existing)) {
            throw FunctionAlreadyExistsException(m_name, getSourceLocation());
        }
        throw VariableAlreadyExistsException(m_name, getSourceLocation());
    }
    return ExecResult::normal();
}
void FunctionDeclaration::print(std::ostream& os) const {
    os << "fn " << m_name << '(';
    for (std::size_t i = 0; i < m_code->parameters.size(); ++i) {
        if (i > 0) { os << ", "; }
        os << m_code->parameters[i].getName();
    }
    os << ") ";
    printBody(os, m_code->body);
}

ExecResult StructDeclaration::execute(Interpreter& interpreter, const EnvPtr& environment) const {
    return executeTopLevel(interpreter, environment, nullptr);
}

ExecResult StructDeclaration::executeTopLevel(Interpreter&, const EnvPtr& environment, const EnvPtr& exports) const {
    try {
        // Methods are kept in the definition only; they are not declared in the enclosing scope.
        std::vector<std::pair<std::string, std::shared_ptr<runtime::UserFunction>>> methods;
        methods.reserve(m_methods.size());
        for (const auto& method : m_methods) { methods.emplace_back(method->getName(), method->createFunction(environment)); }

        const auto definition = std::make_shared<const runtime::StructDefinition>(m_name, m_fields, std::move(methods), environment);
        const auto constructor = std::make_shared<runtime::StructConstructor>(definition);

        environment->define(m_name, constructor, false);
        if (exports && m_exported) { exports->define(m_name, constructor, false); }
    } catch (FalxException& e) {
        e.withLocation(getSourceLocation());
        throw;
    }
    return ExecResult::normal();
}
void StructDeclaration::print(std::ostream& os) const {
    os << "struct " << m_name << " { ";
    for (const auto& field : m_fields) { os << field.getName() << "; "; }
    for (const auto& method : m_methods) { os << *method << "; "; }
    os << '}';
}

} // namespace falx::ast
