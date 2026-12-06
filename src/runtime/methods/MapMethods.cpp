// Methods available on map values: keys, values, entries, ...

#include <array>

#include "../objects/FalxArray.h"
#include "../objects/FalxBoolean.h"
#include "../objects/FalxMap.h"
#include "../objects/FalxNull.h"
#include "Methods.h"

namespace falx::runtime {

namespace {

FalxMap& map(const ValuePtr& self) { return static_cast<FalxMap&>(*self); }

ValuePtr keys(Interpreter&, const ValuePtr& self, ValueList&) {
    return makeArray(map(self).keysList());
}
ValuePtr values(Interpreter&, const ValuePtr& self, ValueList&) {
    return makeArray(map(self).valuesList());
}
ValuePtr isEmpty(Interpreter&, const ValuePtr& self, ValueList&) {
    return makeBoolean(map(self).empty());
}
ValuePtr contains(Interpreter&, const ValuePtr& self, ValueList& args) {
    return makeBoolean(map(self).contains(args[0]));
}
ValuePtr copy(Interpreter&, const ValuePtr& self, ValueList&) {
    return makeMap(map(self).copyEntries());
}
ValuePtr remove(Interpreter&, const ValuePtr& self, ValueList& args) {
    map(self).remove(args[0]);
    return self;
}
ValuePtr clear(Interpreter&, const ValuePtr& self, ValueList&) {
    map(self).clear();
    return makeNull();
}
ValuePtr entries(Interpreter&, const ValuePtr& self, ValueList&) {
    ValueList pairs;
    for (const auto& [key, value] : map(self).entries()) { pairs.push_back(makeArray({key, value})); }
    return makeArray(std::move(pairs));
}

constexpr std::array<MethodSpec, 8> kMapMethods{{
    {"keys", 0, true, keys},
    {"isEmpty", 0, true, isEmpty},
    {"contains", 1, true, contains},
    {"copy", 0, true, copy},
    {"remove", 1, true, remove},
    {"clear", 0, true, clear},
    {"values", 0, true, values},
    {"entries", 0, true, entries},
}};

} // namespace

std::span<const MethodSpec> mapMethods() {
    return kMapMethods;
}

} // namespace falx::runtime
