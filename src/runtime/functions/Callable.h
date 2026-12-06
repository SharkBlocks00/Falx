#pragma once

#include <cstddef>
#include <functional>
#include <string>

#include "../objects/FalxValue.h"

namespace falx::runtime {

/// Anything that can be called with `f(...)`.
class Callable : public FalxValue {
public:
    /// True if the call must supply exactly `arity()` arguments (checked before `call`).
    [[nodiscard]] virtual bool isStrict() const = 0;
    [[nodiscard]] virtual std::size_t arity() const = 0;
    [[nodiscard]] virtual ValuePtr call(Interpreter& interpreter, ValueList& arguments) = 0;

    [[nodiscard]] std::string getTypeName() const override { return "callable"; }
};

/// A function implemented in C++: builtins, bound methods and native module functions.
class NativeFunction : public Callable {
public:
    using Handler = std::function<ValuePtr(Interpreter&, ValueList&)>;

    NativeFunction(std::string name, std::size_t arity, bool strict, Handler handler)
        : m_name(std::move(name)), m_arity(arity), m_strict(strict), m_handler(std::move(handler)) {}

    [[nodiscard]] bool isStrict() const override { return m_strict; }
    [[nodiscard]] std::size_t arity() const override { return m_arity; }
    [[nodiscard]] ValuePtr call(Interpreter& interpreter, ValueList& arguments) override { return m_handler(interpreter, arguments); }

    [[nodiscard]] const std::string& name() const { return m_name; }
    [[nodiscard]] std::string asString() const override { return "<native function " + m_name + ">"; }

private:
    std::string m_name;
    std::size_t m_arity;
    bool m_strict;
    Handler m_handler;
};

[[nodiscard]] inline ValuePtr makeNative(std::string name, const std::size_t arity, const bool strict, NativeFunction::Handler handler) {
    return std::make_shared<NativeFunction>(std::move(name), arity, strict, std::move(handler));
}

} // namespace falx::runtime
