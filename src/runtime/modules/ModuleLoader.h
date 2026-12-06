#pragma once

#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "../RuntimeFwd.h"

namespace falx::runtime {

class FalxModule;

class ModuleLoader {
public:
    ModuleLoader(Interpreter& interpreter, std::filesystem::path projectDirectory);

    [[nodiscard]] ValuePtr load(const std::string& name, const std::optional<std::filesystem::path>& relativeTo = std::nullopt);
    [[nodiscard]] ValuePtr loadInternal(const std::string& name);
    [[nodiscard]] ValuePtr loadStd(const std::string& name);

private:
    [[nodiscard]] ValuePtr loadSource(const std::string& name, const std::filesystem::path& path, const std::string& source, bool isStandardLibrary);

    Interpreter& m_interpreter;
    std::filesystem::path m_projectDirectory;
    std::vector<std::filesystem::path> m_loading;
    std::map<std::filesystem::path, ValuePtr> m_cache;
};

[[nodiscard]] ValuePtr makeRequireFunction(ModuleLoader& loader, std::optional<std::filesystem::path> relativeTo);

} // namespace falx::runtime
