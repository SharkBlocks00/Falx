#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "FalxRuntimeException.h"


namespace falx::diagnostics {

/// "a -> b -> c" built from module file names (without extension).
inline std::string dependencyChain(const std::filesystem::path& path, const std::vector<std::filesystem::path>& modules) {
    std::string chain;
    for (const auto& module : modules) { chain += module.stem().string() + " -> "; }
    return chain + path.stem().string();
}

class CircularModuleDependencyException : public FalxRuntimeException {
public:
    CircularModuleDependencyException(const std::filesystem::path& path, const std::vector<std::filesystem::path>& modules, std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxRuntimeException(dependencyChain(path, modules), location) {}
};

class ExportMutableValueException : public FalxRuntimeException {
public:
    using FalxRuntimeException::FalxRuntimeException;
};

class ModuleNotFoundException : public FalxRuntimeException {
public:
    ModuleNotFoundException(const std::string& name, const std::string& path, std::optional<ast::SourceLocation> location = std::nullopt)
        : FalxRuntimeException(std::string("Cannot find module '") + std::string(name) + std::string("' in path '") + std::string(path) + std::string("'"), location) {}
};

} // namespace falx::diagnostics
