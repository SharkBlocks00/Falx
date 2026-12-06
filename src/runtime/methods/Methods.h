#pragma once

#include <cstddef>
#include <span>
#include <string_view>

#include "../functions/Callable.h"

namespace falx::runtime {

/// A method implemented in C++ for one of the builtin value types.
struct MethodSpec {
    std::string_view name;
    std::size_t arity;
    bool strict;
    ValuePtr (*impl)(Interpreter& interpreter, const ValuePtr& self, ValueList& arguments);
};

/// The method tables (defined in StringMethods.cpp, ArrayMethods.cpp and MapMethods.cpp).
[[nodiscard]] std::span<const MethodSpec> stringMethods();
[[nodiscard]] std::span<const MethodSpec> arrayMethods();
[[nodiscard]] std::span<const MethodSpec> mapMethods();

/// Looks `name` up in `table` and, if found, returns a callable bound to `self`; otherwise nullptr.
[[nodiscard]] ValuePtr bindMethod(std::span<const MethodSpec> table, const ValuePtr& self, const std::string& name);

} // namespace falx::runtime
