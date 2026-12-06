#include "Methods.h"

namespace falx::runtime {

ValuePtr bindMethod(const std::span<const MethodSpec> table, const ValuePtr& self, const std::string& name) {
    for (const MethodSpec& spec : table) {
        if (spec.name == name) {
            return makeNative(name, spec.arity, spec.strict,
                [self, impl = spec.impl](Interpreter& interpreter, ValueList& arguments) {
                    return impl(interpreter, self, arguments);
                });
        }
    }
    return nullptr;
}

} // namespace falx::runtime
