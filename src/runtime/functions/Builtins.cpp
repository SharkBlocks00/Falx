#include "Builtins.h"

#include <iostream>
#include <string>

#include "../../diagnostics/exceptions/runtime/MethodExceptions.h"
#include "../../diagnostics/exceptions/runtime/FalxRuntimeException.h"
#include "../environment/Environment.h"
#include "../interpreter/Interpreter.h"
#include "../modules/ModuleLoader.h"
#include "../objects/FalxBoolean.h"
#include "../objects/FalxNull.h"
#include "../objects/FalxString.h"
#include "Callable.h"

namespace falx::runtime {

using namespace diagnostics;

namespace {

ValuePtr output(Interpreter& interpreter, ValueList& arguments) {
    // Only the first argument is printed for now.
    interpreter.out() << (arguments.empty() ? std::string{} : arguments.front()->asString()) << '\n';
    return makeNull();
}

ValuePtr request(Interpreter& interpreter, ValueList& arguments) {
    if (!arguments.empty()) {
        interpreter.out() << arguments.front()->asString() << '\n';
    }
    std::string line;
    std::getline(interpreter.in(), line);
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    return makeString(std::move(line));
}

ValuePtr typeOf(Interpreter&, ValueList& arguments) {
    return makeString(arguments.at(0)->getTypeName());
}

ValuePtr assertTrue(Interpreter&, ValueList& arguments) {
    if (arguments.empty()) {
        throw InvalidArgumentCountException(0, 1, "assert() requires at least one argument, but got 0");
    }
    if (!arguments[0]->asBool()) {
        if (arguments.size() > 1) {
            throw AssertionFailedException(arguments[1]->asString());
        }
        throw AssertionFailedException();
    }
    return makeNull();
}

} // namespace

void registerBuiltins(Interpreter& interpreter) {
    // Must be constants
    const EnvPtr& globals = interpreter.globals();
    globals->define("output", makeNative("output", 1, false, output), false);
    globals->define("request", makeNative("request", 1, false, request), false);
    globals->define("typeof", makeNative("typeof", 1, true, typeOf), false);
    globals->define("assert", makeNative("assert", 2, false, assertTrue), false);
    globals->define("require", makeRequireFunction(interpreter.moduleLoader(), std::nullopt), false);
}

} // namespace falx::runtime
