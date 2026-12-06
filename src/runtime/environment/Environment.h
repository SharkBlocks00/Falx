#pragma once

#include <string>
#include <unordered_map>
#include <vector>

#include "../RuntimeFwd.h"

namespace falx::runtime {

struct Variable {
    ValuePtr value;
    bool isMutable{true};
};

class Environment : public std::enable_shared_from_this<Environment> {
public:
    explicit Environment(EnvPtr parent = nullptr, bool isStandardLibrary = false);

    [[nodiscard]] static EnvPtr create(EnvPtr parent = nullptr, bool isStandardLibrary = false);

    void define(const std::string& name, const ValuePtr& value, bool isMutable = true);
    void assign(const std::string& name, const ValuePtr& value);
    void checkAssignable(const std::string& name) const;
    void assignLocal(const std::string& name, const ValuePtr& value);

    [[nodiscard]] ValuePtr get(const std::string& name) const;
    [[nodiscard]] ValuePtr getLocal(const std::string& name) const;

    [[nodiscard]] bool hasLocal(const std::string& name) const { return m_variables.contains(name); }
    [[nodiscard]] const EnvPtr& parent() const { return m_parent; }
    [[nodiscard]] bool isStandardLibrary() const { return m_isStandardLibrary; }

    [[nodiscard]] const std::vector<std::string>& names() const { return m_order; }
    [[nodiscard]] const Variable* findLocal(const std::string& name) const;

private:
    EnvPtr m_parent;
    std::unordered_map<std::string, Variable> m_variables;
    std::vector<std::string> m_order;
    bool m_isStandardLibrary;
};

} // namespace falx::runtime
