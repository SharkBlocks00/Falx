// Methods available on string values: "text".toUpper(), "a,b".split(","), ...

#include <array>

#include "../../diagnostics/exceptions/AllExceptions.h"
#include "../../helpers/Format.h"
#include "../objects/FalxArray.h"
#include "../objects/FalxBoolean.h"
#include "../objects/FalxNumber.h"
#include "../objects/FalxString.h"
#include "Methods.h"

namespace falx::runtime {

namespace {

using diagnostics::ExpectedValueException;

const std::string& text(const ValuePtr& self) { return static_cast<const FalxString&>(*self).value(); }

ValuePtr toUpper(Interpreter&, const ValuePtr& self, ValueList&) {
    return makeString(util::toUpperAscii(text(self)));
}
ValuePtr toLower(Interpreter&, const ValuePtr& self, ValueList&) {
    return makeString(util::toLowerAscii(text(self)));
}
ValuePtr trim(Interpreter&, const ValuePtr& self, ValueList&) {
    return makeString(util::trimWhitespace(text(self)));
}
ValuePtr toInt(Interpreter&, const ValuePtr& self, ValueList&) {
    return makeNumber(self->asInt());
}
ValuePtr toReal(Interpreter&, const ValuePtr& self, ValueList&) {
    return makeNumber(self->asDouble());
}

ValuePtr contains(Interpreter&, const ValuePtr& self, ValueList& args) {
    return makeBoolean(text(self).find(args[0]->asString()) != std::string::npos);
}
ValuePtr endsWith(Interpreter&, const ValuePtr& self, ValueList& args) {
    const std::string suffix = args[0]->asString();
    const std::string& value = text(self);

    return makeBoolean(value.size() >= suffix.size() && value.compare(value.size() - suffix.size(), suffix.size(), suffix) == 0);
}
ValuePtr startsWith(Interpreter&, const ValuePtr& self, ValueList& args) {
    return makeBoolean(text(self).starts_with(args[0]->asString()));
}
ValuePtr replace(Interpreter&, const ValuePtr& self, ValueList& args) {
    return makeString(util::replaceAll(text(self), args[0]->asString(), args[1]->asString()));
}
ValuePtr split(Interpreter&, const ValuePtr& self, ValueList& args) {
    const std::string separator = args[0]->asString();
    if (separator.empty()) {
        throw ExpectedValueException("Empty seperator on split method");
    }

    ValueList parts;
    for (auto& part : util::splitOn(text(self), separator)) {
        parts.push_back(makeString(std::move(part)));
    }

    return makeArray(std::move(parts));
}

constexpr std::array<MethodSpec, 10> kStringMethods{{
    {"toUpper", 0, true, toUpper},
    {"toLower", 0, true, toLower},
    {"trim", 0, true, trim},
    {"toInt", 0, true, toInt},
    {"toReal", 0, true, toReal},
    {"contains", 1, true, contains},
    {"endsWith", 1, true, endsWith},
    {"startsWith", 1, true, startsWith},
    {"replace", 2, true, replace},
    {"split", 1, true, split},
}};

} // namespace

std::span<const MethodSpec> stringMethods() {
    return kStringMethods;
}

} // namespace falx::runtime
