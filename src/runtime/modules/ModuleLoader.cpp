#include "ModuleLoader.h"

#include <algorithm>
#include <fstream>
#include <sstream>

#include "../../diagnostics/exceptions/AllExceptions.h"
#include "../../lexer/Lexer.h"
#include "../../modules/NativeModules.h"
#include "../../parser/Parser.h"
#include "../environment/Environment.h"
#include "../functions/Callable.h"
#include "../interpreter/Interpreter.h"
#include "../objects/FalxModule.h"
#include "../objects/FalxString.h"

namespace falx::runtime {

using namespace diagnostics;
namespace fs = std::filesystem;

namespace {

/// Standard library modules are not files; they get a stable pseudo path so they can be cached and cycle-checked.
fs::path stdPath(const std::string& name) { return fs::path("<std>") / (name + ".flx"); }
bool isStdPath(const fs::path& path) { return !path.empty() && *path.begin() == "<std>"; }

bool isInside(const fs::path& path, const fs::path& directory) {
    const auto [dirEnd, pathIt] = std::mismatch(directory.begin(), directory.end(), path.begin(), path.end());
    return dirEnd == directory.end();
}

std::string trimLeadingSlash(const std::string& name) { return !name.empty() && name.front() == '/' ? name.substr(1) : name; }

} // namespace

ModuleLoader::ModuleLoader(Interpreter& interpreter, fs::path projectDirectory)
    : m_interpreter(interpreter) {
    std::error_code ec;
    m_projectDirectory = fs::weakly_canonical(projectDirectory, ec);
    if (ec) { m_projectDirectory = std::move(projectDirectory); }
}

ValuePtr ModuleLoader::load(const std::string& name, const std::optional<fs::path>& relativeTo) {
    fs::path base = m_projectDirectory;
    if (relativeTo && !isStdPath(*relativeTo)) {
        base = relativeTo->parent_path();
    } else if (!relativeTo && !m_loading.empty() && !isStdPath(m_loading.back())) {
        base = m_loading.back().parent_path();
    }

    std::error_code ec;
    const fs::path path = fs::weakly_canonical(base / (name + ".flx"), ec);
    if (ec || !isInside(path, m_projectDirectory) || !fs::is_regular_file(path, ec)) {
        throw ModuleNotFoundException(name, path.string());
    }

    std::ifstream file(path, std::ios::binary);
    std::ostringstream text;
    text << file.rdbuf();
    return loadSource(name, path, text.str(), false);
}

ValuePtr ModuleLoader::loadInternal(const std::string& name) {
    const std::string moduleName = trimLeadingSlash(name);
    const EnvPtr environment = modules::makeNativeModule(moduleName);
    if (!environment) { throw ModuleNotFoundException(name, "internal module directory"); }
    return std::make_shared<FalxModule>(moduleName, environment);
}

ValuePtr ModuleLoader::loadStd(const std::string& name) {
    const std::string moduleName = trimLeadingSlash(name);
    const auto source = modules::stdSource(moduleName);
    if (!source) { throw ModuleNotFoundException(name, stdPath(moduleName).string()); }
    return loadSource(moduleName, stdPath(moduleName), std::string(*source), true);
}

ValuePtr ModuleLoader::loadSource(const std::string& name, const fs::path& path, const std::string& source, const bool isStandardLibrary) {
    if (std::ranges::find(m_loading, path) != m_loading.end()) {
        throw CircularModuleDependencyException(path, m_loading);
    }
    if (const auto cached = m_cache.find(path); cached != m_cache.end()) { return cached->second; }

    const EnvPtr moduleGlobals = Environment::create(m_interpreter.globals());
    moduleGlobals->define("require", makeRequireFunction(*this, path), false);

    const EnvPtr environment = Environment::create(moduleGlobals, isStandardLibrary);
    const EnvPtr exports = Environment::create(moduleGlobals, isStandardLibrary);
    const auto module = std::make_shared<FalxModule>(name, exports);

    m_cache[path] = module;
    m_loading.push_back(path);
    const std::optional<fs::path> previousFile = m_interpreter.currentFile();

    // Whatever happens, undo the bookkeeping; a failed module must not stay cached.
    const auto restore = [&](const bool failed) {
        m_interpreter.setCurrentFile(previousFile);
        m_loading.pop_back();
        if (failed) { m_cache.erase(path); }
    };

    try {
        const auto tokens = lexer::Lexer(source, path.filename().string()).lex();
        const auto statements = parser::Parser(tokens).parse();
        m_interpreter.setCurrentFile(isStandardLibrary ? previousFile : std::optional<fs::path>(path));
        m_interpreter.execute(statements, environment, exports);
    } catch (...) {
        restore(true);
        throw;
    }
    restore(false);
    return module;
}

ValuePtr makeRequireFunction(ModuleLoader& loader, std::optional<fs::path> relativeTo) {
    return makeNative("require", 1, true, [&loader, relativeTo = std::move(relativeTo)](Interpreter&, ValueList& arguments) -> ValuePtr {
        const std::string moduleName = arguments[0]->asString();

        const std::size_t separator = moduleName.find("::");
        if (separator == std::string::npos) { return loader.load(moduleName, relativeTo); }

        const std::string prefix = moduleName.substr(0, separator);
        // "std::a::b" -> "/a/b", exactly like the Python implementation.
        std::string rest = moduleName.substr(separator);
        for (std::size_t at = 0; (at = rest.find("::", at)) != std::string::npos;) { rest.replace(at, 2, "/"); }

        if (prefix == "_internal") { return loader.loadInternal(rest); }
        if (prefix == "std") { return loader.loadStd(rest); }
        throw ModuleNotFoundException(moduleName, prefix);
    });
}

} // namespace falx::runtime
