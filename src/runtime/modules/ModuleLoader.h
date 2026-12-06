#pragma once

#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "../RuntimeFwd.h"

namespace falx::runtime {

class FalxModule;

/// Resolves and loads modules for `require(...)`:
///   require("name")            a .flx file relative to the requiring file (inside the project)
///   require("std::name")       a Falx-source standard library module (embedded in the executable)
///   require("_internal::name") a module implemented natively in C++
class ModuleLoader {
public:
    ModuleLoader(Interpreter& interpreter, std::filesystem::path projectDirectory);

    /// Loads a project module. `relativeTo` is the file doing the requiring (defaults to the innermost module being loaded).
    [[nodiscard]] ValuePtr load(const std::string& name, const std::optional<std::filesystem::path>& relativeTo = std::nullopt);
    /// `name` looks like "/math".
    [[nodiscard]] ValuePtr loadInternal(const std::string& name);
    /// `name` looks like "/math".
    [[nodiscard]] ValuePtr loadStd(const std::string& name);

private:
    [[nodiscard]] ValuePtr loadSource(const std::string& name, const std::filesystem::path& path, const std::string& source, bool isStandardLibrary);

    Interpreter& m_interpreter;
    std::filesystem::path m_projectDirectory;
    std::vector<std::filesystem::path> m_loading;
    std::map<std::filesystem::path, ValuePtr> m_cache;
};

/// Builds the `require` function that is visible inside a module (or globally when `relativeTo` is empty).
[[nodiscard]] ValuePtr makeRequireFunction(ModuleLoader& loader, std::optional<std::filesystem::path> relativeTo);

} // namespace falx::runtime
