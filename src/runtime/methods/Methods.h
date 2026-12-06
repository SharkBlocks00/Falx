#pragma once

#include <cstddef>
#include <span>
#include <string_view>

#include "../functions/Callable.h"

namespace falx::runtime {

struct MethodSpec {
    std::string_view name;
    std::size_t arity;
    bool strict;
    ValuePtr (*impl)(Interpreter& interpreter, const ValuePtr& self, ValueList& arguments);
};

[[nodiscard]] std::span<const MethodSpec> stringMethods();
[[nodiscard]] std::span<const MethodSpec> arrayMethods();
[[nodiscard]] std::span<const MethodSpec> mapMethods();

[[nodiscard]] ValuePtr bindMethod(std::span<const MethodSpec> table, const ValuePtr& self, const std::string& name);

} // namespace falx::runtime
