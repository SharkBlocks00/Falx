// Native (`_internal::`) modules: math, random, fio, time and exceptions.
// The `std::` modules are thin Falx wrappers around these.

#include "NativeModules.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <cmath>
#include "PythonRandom.h"
#include <sstream>
#include <thread>

#include "../diagnostics/DiagnosticRegistry.h"
#include "../diagnostics/exceptions/AllExceptions.h"
#include "../helpers/Format.h"
#include "../runtime/environment/Environment.h"
#include "../runtime/functions/Callable.h"
#include "../runtime/interpreter/Interpreter.h"
#include "../runtime/objects/FalxBoolean.h"
#include "../runtime/objects/FalxExceptionValue.h"
#include "../runtime/objects/FalxFile.h"
#include "../runtime/objects/FalxMap.h"
#include "../runtime/objects/FalxNull.h"
#include "../runtime/objects/FalxNumber.h"
#include "../runtime/objects/FalxString.h"
#include "../runtime/objects/FalxTuple.h"

namespace falx::modules {

using namespace diagnostics;
using runtime::EnvPtr;
using runtime::Interpreter;
using runtime::ValueList;
using runtime::ValuePtr;

namespace {

void defineFunction(const EnvPtr& env, const std::string& name, const std::size_t arity, const bool strict, runtime::NativeFunction::Handler handler) {
    env->define(name, runtime::makeNative(name, arity, strict, std::move(handler)), false);
}

void defineConstant(const EnvPtr& env, const std::string& name, const double value) {
    env->define(name, runtime::makeNumber(value), false);
}

/// A number as an integer if it is whole and fits, otherwise as a double (Python's int results for floor/ceil/...).
ValuePtr wholeNumber(const double value) {
    if (std::isfinite(value) && std::abs(value) < 9.2e18) { return runtime::makeNumber(static_cast<std::int64_t>(value)); }
    return runtime::makeNumber(value);
}

// ---------------------------------------------------------------- math

EnvPtr makeMath() {
    const EnvPtr env = runtime::Environment::create();

    defineConstant(env, "pi", 3.141592653589793);
    defineConstant(env, "e", 2.718281828459045);
    defineConstant(env, "tau", 6.283185307179586);
    defineConstant(env, "phi", 1.6180339887);
    defineConstant(env, "sqrt2", std::sqrt(2.0));
    defineConstant(env, "sqrt3", std::sqrt(3.0));
    defineConstant(env, "ln2", std::log(2.0));
    defineConstant(env, "ln10", std::log(10.0));
    defineConstant(env, "log2e", 1.44269504089);
    defineConstant(env, "log10e", 0.4342944819);
    defineConstant(env, "epsilon", std::ldexp(1.0, -52));

    // Integers stay integers; floats are rounded to an integer like Python's math.floor and friends.
    const auto rounding = [](double (*op)(double)) {
        return [op](Interpreter&, ValueList& args) -> ValuePtr {
            const runtime::Number number = args[0]->asNumber();
            if (std::holds_alternative<std::int64_t>(number)) { return runtime::makeNumber(number); }
            return wholeNumber(op(std::get<double>(number)));
        };
    };
    defineFunction(env, "floor", 1, true, rounding([](double v) { return std::floor(v); }));
    defineFunction(env, "ceil", 1, true, rounding([](double v) { return std::ceil(v); }));
    defineFunction(env, "trunc", 1, true, rounding([](double v) { return std::trunc(v); }));
    defineFunction(env, "round", 1, true, rounding([](double v) { return std::nearbyint(v); })); // ties to even

    defineFunction(env, "sqrt", 1, true, [](Interpreter&, ValueList& args) -> ValuePtr {
        const double value = args[0]->asDouble();
        if (value < 0) { throw ExpectedValueException("Cannot square root a negative number."); }
        return runtime::makeNumber(std::sqrt(value));
    });
    return env;
}

// -------------------------------------------------------------- random

/// CPython's hash() of a float, used because `random.seed(1.5)` seeds from that hash.
std::uint64_t pythonFloatHashMagnitude(const double value) {
    constexpr std::uint64_t modulus = (1ULL << 61) - 1;
    if (std::isnan(value)) { return 0; }
    if (std::isinf(value)) { return 314159; }

    int exponent = 0;
    double mantissa = std::frexp(std::fabs(value), &exponent);
    std::uint64_t x = 0;

    while (mantissa != 0.0) {
        x = ((x << 28) & modulus) | (x >> (61 - 28));
        mantissa *= 268435456.0; // 2^28
        exponent -= 28;
        const auto chunk = static_cast<std::uint64_t>(mantissa);
        mantissa -= static_cast<double>(chunk);
        x += chunk;
        if (x >= modulus) { x -= modulus; }
    }

    const int shift = exponent >= 0 ? exponent % 61 : 60 - ((-1 - exponent) % 61);
    x = ((x << shift) & modulus) | (x >> (61 - shift));
    return x;
}

EnvPtr makeRandom() {
    const EnvPtr env = runtime::Environment::create();

    defineFunction(env, "random", 0, true, [](Interpreter&, ValueList&) -> ValuePtr {
        return runtime::makeNumber(globalRandom().random());
    });

    defineFunction(env, "random_int", 2, true, [](Interpreter&, ValueList& args) -> ValuePtr {
        const double low = args[0]->asDouble();
        const double high = args[1]->asDouble();
        if (std::floor(low) != low || std::floor(high) != high) {
            throw ExpectedValueException("randomInt() bounds must be whole numbers.");
        }
        if (low > high) { throw ExpectedValueException("empty range in randrange(" + args[0]->asString() + ", " + std::to_string(static_cast<std::int64_t>(high) + 1) + ")"); }
        return runtime::makeNumber(globalRandom().randomInt(static_cast<std::int64_t>(low), static_cast<std::int64_t>(high)));
    });

    defineFunction(env, "seed", 1, true, [](Interpreter&, ValueList& args) -> ValuePtr {
        const ValuePtr& value = args[0];
        if (std::dynamic_pointer_cast<runtime::FalxNull>(value)) {
            globalRandom().seedFromEntropy();
        } else if (const auto number = std::dynamic_pointer_cast<runtime::FalxNumber>(value)) {
            if (number->isInteger()) {
                const std::int64_t integer = number->asInt();
                globalRandom().seedInteger(integer < 0 ? 0 - static_cast<std::uint64_t>(integer) : static_cast<std::uint64_t>(integer));
            } else {
                globalRandom().seedInteger(pythonFloatHashMagnitude(number->asDouble()));
            }
        } else if (std::dynamic_pointer_cast<runtime::FalxString>(value)) {
            globalRandom().seedString(value->asString());
        } else {
            throw ExpectedValueException("Cannot set seed with '" + value->getTypeName() + "'");
        }
        return runtime::makeNull();
    });

    // Same shape as Python's random.getstate(): (3, (624 words..., position), null).
    defineFunction(env, "get_state", 0, true, [](Interpreter&, ValueList&) -> ValuePtr {
        const auto state = globalRandom().getState();
        ValueList words;
        words.reserve(PythonRandom::kStateSize + 1);
        for (const auto word : state.words) { words.push_back(runtime::makeNumber(static_cast<std::int64_t>(word))); }
        words.push_back(runtime::makeNumber(static_cast<std::int64_t>(state.index)));
        return runtime::makeTuple({runtime::makeNumber(static_cast<std::int64_t>(3)), runtime::makeTuple(std::move(words)), runtime::makeNull()});
    });

    defineFunction(env, "set_state", 1, true, [](Interpreter&, ValueList& args) -> ValuePtr {
        const auto outer = std::dynamic_pointer_cast<runtime::FalxTuple>(args[0]);
        if (!outer) { throw ExpectedValueException("Cannot set random with '" + args[0]->getTypeName() + "'"); }
        const auto& parts = outer->values();
        if (parts.size() != 3) { throw ExpectedValueException("Invalid random state: expected 3 items, got " + std::to_string(parts.size())); }

        const auto asInteger = [](const ValuePtr& item) -> std::int64_t {
            const auto number = std::dynamic_pointer_cast<runtime::FalxNumber>(item);
            if (!number || !number->isInteger()) { throw ExpectedValueException("Invalid random state: state must contain integers"); }
            return number->asInt();
        };

        const std::int64_t version = asInteger(parts[0]);
        if (version != 3) {
            throw ExpectedValueException("Invalid random state: state with version " + std::to_string(version) + " passed to Random.setstate() of version 3");
        }
        const auto internal = std::dynamic_pointer_cast<runtime::FalxTuple>(parts[1]);
        if (!internal) { throw ExpectedValueException("Invalid random state: the state vector must be a tuple"); }
        const auto& items = internal->values();
        if (items.size() != PythonRandom::kStateSize + 1) { throw ExpectedValueException("Invalid random state: state vector is the wrong size"); }

        PythonRandom::State state;
        for (std::size_t i = 0; i < PythonRandom::kStateSize; ++i) {
            const std::int64_t word = asInteger(items[i]);
            if (word < 0 || word > 0xFFFFFFFFLL) { throw ExpectedValueException("Invalid random state: expected 32-bit integers"); }
            state.words[i] = static_cast<std::uint32_t>(word);
        }
        const std::int64_t index = asInteger(items[PythonRandom::kStateSize]);
        if (index < 0 || index > static_cast<std::int64_t>(PythonRandom::kStateSize)) { throw ExpectedValueException("Invalid random state: invalid state"); }
        state.index = static_cast<std::uint32_t>(index);

        globalRandom().setState(state);
        return args[0];
    });
    return env;
}

// ---------------------------------------------------------------- time

ValuePtr calendarMap(const std::tm& tm, const long microseconds) {
    return runtime::makeMap({
        {runtime::makeString("year"), runtime::makeNumber(tm.tm_year + 1900)},
        {runtime::makeString("month"), runtime::makeNumber(tm.tm_mon + 1)},
        {runtime::makeString("day"), runtime::makeNumber(tm.tm_mday)},
        {runtime::makeString("hour"), runtime::makeNumber(tm.tm_hour)},
        {runtime::makeString("minute"), runtime::makeNumber(tm.tm_min)},
        {runtime::makeString("second"), runtime::makeNumber(tm.tm_sec)},
        {runtime::makeString("microsecond"), runtime::makeNumber(static_cast<std::int64_t>(microseconds))},
    });
}

ValuePtr now(const bool utc) {
    const auto point = std::chrono::system_clock::now();
    const std::time_t seconds = std::chrono::system_clock::to_time_t(point);
    const long micros = static_cast<long>(std::chrono::duration_cast<std::chrono::microseconds>(point.time_since_epoch()).count() % 1000000);
    std::tm tm{};
#ifdef _WIN32
    if (utc) { gmtime_s(&tm, &seconds); } else { localtime_s(&tm, &seconds); }
#else
    if (utc) { gmtime_r(&seconds, &tm); } else { localtime_r(&seconds, &tm); }
#endif
    return calendarMap(tm, micros);
}

EnvPtr makeTime() {
    const EnvPtr env = runtime::Environment::create();

    defineFunction(env, "time", 0, true, [](Interpreter&, ValueList&) -> ValuePtr {
        return runtime::makeNumber(std::chrono::duration<double>(std::chrono::system_clock::now().time_since_epoch()).count());
    });
    defineFunction(env, "monotonic", 0, true, [](Interpreter&, ValueList&) -> ValuePtr {
        return runtime::makeNumber(std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count());
    });
    defineFunction(env, "sleep", 1, true, [](Interpreter& interpreter, ValueList& args) -> ValuePtr {
        const auto number = std::dynamic_pointer_cast<runtime::FalxNumber>(args[0]);
        if (!number) { throw UnexpectedTypeException("number", args[0]->getTypeName()); }
        const double seconds = number->asDouble();
        if (seconds < 0) { throw ExpectedValueException("sleep length must be non-negative"); }
        // Sleep in small slices so a cancelled run (test timeout) stops promptly.
        const auto end = std::chrono::steady_clock::now() + std::chrono::duration<double>(seconds);
        while (std::chrono::steady_clock::now() < end) {
            interpreter.checkCancelled();
            const auto left = std::chrono::duration_cast<std::chrono::steady_clock::duration>(end - std::chrono::steady_clock::now());
            std::this_thread::sleep_for(std::min<std::chrono::steady_clock::duration>(left, std::chrono::milliseconds(20)));
        }
        return runtime::makeNull();
    });
    defineFunction(env, "utc_now", 0, true, [](Interpreter&, ValueList&) { return now(true); });
    defineFunction(env, "local_now", 0, true, [](Interpreter&, ValueList&) { return now(false); });
    return env;
}

// ----------------------------------------------------------------- fio

std::shared_ptr<runtime::FalxFile> asFile(const ValuePtr& value) {
    auto file = std::dynamic_pointer_cast<runtime::FalxFile>(value);
    if (!file) { throw ExpectedValueException("Expected file, got '" + value->getTypeName() + "'"); }
    return file;
}

ValuePtr openFile(Interpreter& interpreter, ValueList& args) {
    namespace fs = std::filesystem;

    const std::string rawPath = args[0]->asString();
    fs::path path{std::u8string(rawPath.begin(), rawPath.end())};
    std::string mode = args[1]->asString();

    if (mode.find('b') != std::string::npos) { throw InvalidFileModeException(mode); }
    std::erase(mode, 't');
    if (mode != "r" && mode != "w" && mode != "a" && mode != "x" && mode != "r+" && mode != "w+" && mode != "a+" && mode != "x+") {
        throw InvalidFileModeException(args[1]->asString());
    }

    if (!path.is_absolute() && interpreter.currentFile()) { path = interpreter.currentFile()->parent_path() / path; }
    std::error_code ec;
    if (const fs::path resolved = fs::weakly_canonical(path, ec); !ec) { path = resolved; }
    const std::string shown = path.string();

    const bool plus = mode.size() == 2;
    const char kind = mode[0];

    const bool exists = fs::exists(path, ec);
    if (exists && fs::is_directory(path, ec)) { throw NotAFileException(shown); }
    if (!exists) {
        if (kind == 'r') { throw FileNotFoundException(shown); }
        if (path.has_parent_path()) {
            if (!fs::exists(path.parent_path(), ec)) { throw FileNotFoundException(shown); }
            if (!fs::is_directory(path.parent_path(), ec)) { throw NotADirectoryException(shown); }
        }
    }
    if (exists && kind == 'x') { throw FileAlreadyExistsException(shown); }

    std::ios::openmode flags = std::ios::binary;
    switch (kind) {
        case 'r': flags |= std::ios::in | (plus ? std::ios::out : std::ios::openmode{}); break;
        case 'w':
        case 'x': flags |= std::ios::out | std::ios::trunc | (plus ? std::ios::in : std::ios::openmode{}); break;
        default: flags |= std::ios::out | std::ios::app | (plus ? std::ios::in : std::ios::openmode{}); break;
    }

    std::fstream stream(path, flags);
    if (!stream.is_open()) {
        if (exists) { throw PermissionDeniedException(shown); }
        throw IOErrorException("Could not open '" + shown + "': " + std::strerror(errno));
    }
    return std::make_shared<runtime::FalxFile>(shown, std::move(stream), kind == 'r' || plus, kind != 'r' || plus);
}

/// Reads up to `count` UTF-8 code points (all of them when `count` is negative).
std::string readCodePoints(std::fstream& stream, const std::int64_t count) {
    std::string out;
    std::int64_t taken = 0;
    char c = 0;
    while ((count < 0 || taken < count) && stream.get(c)) {
        out.push_back(c);
        const auto lead = static_cast<unsigned char>(c);
        const int extra = lead >= 0xF0 ? 3 : lead >= 0xE0 ? 2 : lead >= 0xC0 ? 1 : 0;
        for (int i = 0; i < extra && stream.get(c); ++i) { out.push_back(c); }
        ++taken;
    }
    stream.clear(); // hitting the end of the file is not an error for a read
    return out;
}

EnvPtr makeFio() {
    const EnvPtr env = runtime::Environment::create();

    defineFunction(env, "open", 2, true, openFile);

    defineFunction(env, "close", 1, true, [](Interpreter&, ValueList& args) -> ValuePtr {
        asFile(args[0])->close();
        return runtime::makeNull();
    });

    // read(file) reads everything; read(file, n) reads n characters.
    defineFunction(env, "read", 2, false, [](Interpreter&, ValueList& args) -> ValuePtr {
        if (args.empty() || args.size() > 2) {
            throw InvalidArgumentCountException(static_cast<std::int64_t>(args.size()), 2);
        }
        const auto file = asFile(args[0]);
        const std::int64_t size = args.size() == 2 ? args[1]->asInt() : -1;
        if (!file->isOpen()) { throw FileClosedException(file->path()); }
        if (!file->readable()) { throw IOErrorException("Unsupported operation: 'file'"); }
        return runtime::makeString(readCodePoints(file->stream(), size));
    });

    defineFunction(env, "write", 2, true, [](Interpreter&, ValueList& args) -> ValuePtr {
        const auto file = asFile(args[0]);
        const std::string data = args[1]->asString();
        if (!file->isOpen()) { throw FileClosedException(file->path()); }
        if (!file->writable()) { throw IOErrorException("Unsupported operation: 'file'"); }
        file->stream().write(data.data(), static_cast<std::streamsize>(data.size()));
        file->stream().flush();
        if (!file->stream()) { throw IOErrorException("Could not write to '" + file->path() + "'"); }
        return runtime::makeNumber(util::utf8Length(data));
    });
    return env;
}

// ---------------------------------------------------------- exceptions

EnvPtr makeExceptions() {
    const EnvPtr env = runtime::Environment::create();

    const auto constructor = [](const std::string& typeName) {
        return [typeName](Interpreter&, ValueList& args) -> ValuePtr {
            return std::make_shared<runtime::FalxExceptionValue>(typeName, args.empty() ? std::string{} : args[0]->asString());
        };
    };

    // `Exception` is the base type; every other diagnostic type is exposed under its own name.
    defineFunction(env, "Exception", 1, false, constructor("Exception"));
    for (const DiagnosticDefinition* definition : DiagnosticRegistry::allDefinitions()) {
        if (definition->name == "FalxThrowable" || definition->name == "Exception") { continue; }
        defineFunction(env, definition->name, 1, false, constructor(definition->name));
    }
    return env;
}

} // namespace

EnvPtr makeNativeModule(const std::string_view name) {
    if (name == "math") { return makeMath(); }
    if (name == "random") { return makeRandom(); }
    if (name == "fio") { return makeFio(); }
    if (name == "time") { return makeTime(); }
    if (name == "exceptions") { return makeExceptions(); }
    return nullptr;
}

} // namespace falx::modules
