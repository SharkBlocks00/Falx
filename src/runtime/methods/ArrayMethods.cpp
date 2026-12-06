// Methods available on array values: push, pop, sort, ...

#include <algorithm>
#include <array>

#include "../objects/FalxArray.h"
#include "../objects/FalxBoolean.h"
#include "../objects/FalxNull.h"
#include "Methods.h"

namespace falx::runtime {

namespace {

FalxArray& array(const ValuePtr& self) { return static_cast<FalxArray&>(*self); }

ValuePtr clear(Interpreter&, const ValuePtr& self, ValueList&) { array(self).clear(); return makeNull(); }
ValuePtr contains(Interpreter&, const ValuePtr& self, ValueList& args) { return makeBoolean(array(self).contains(args[0])); }
ValuePtr copy(Interpreter&, const ValuePtr& self, ValueList&) { return makeArray(array(self).values()); }
ValuePtr isEmpty(Interpreter&, const ValuePtr& self, ValueList&) { return makeBoolean(array(self).values().empty()); }
ValuePtr insert(Interpreter&, const ValuePtr& self, ValueList& args) { array(self).insert(args[0]->asInt(), args[1]); return self; }
ValuePtr pop(Interpreter&, const ValuePtr& self, ValueList&) { return array(self).pop(); }
ValuePtr push(Interpreter&, const ValuePtr& self, ValueList& args) { array(self).push(args[0]); return self; }
ValuePtr remove(Interpreter&, const ValuePtr& self, ValueList& args) { return array(self).remove(args[0]->asInt()); }
ValuePtr reverse(Interpreter&, const ValuePtr& self, ValueList&) {
    std::ranges::reverse(array(self).values());
    return self;
}
ValuePtr sort(Interpreter&, const ValuePtr& self, ValueList&) {
    // Sort a copy so a failing comparison (mixed types) leaves the array untouched.
    ValueList sorted = array(self).values();
    std::ranges::stable_sort(sorted, [](const ValuePtr& a, const ValuePtr& b) { return a->compareTo(b) < 0; });
    array(self).values() = std::move(sorted);
    return self;
}

constexpr std::array<MethodSpec, 10> kArrayMethods{{
    {"clear", 0, true, clear},
    {"contains", 1, true, contains},
    {"copy", 0, true, copy},
    {"isEmpty", 0, true, isEmpty},
    {"insert", 2, true, insert},
    {"pop", 0, true, pop},
    {"push", 1, true, push},
    {"remove", 1, true, remove},
    {"reverse", 0, true, reverse},
    {"sort", 0, true, sort},
}};

} // namespace

std::span<const MethodSpec> arrayMethods() { return kArrayMethods; }

} // namespace falx::runtime
