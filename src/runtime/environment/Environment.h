#pragma once

#include <string>
#include <unordered_map>
#include <vector>

#include "../RuntimeFwd.h"

namespace falx::runtime {

/// A named slot in an Environment.
struct Variable {
    ValuePtr value;
    bool isMutable{true};
};

/// A lexical scope. Scopes are shared (`EnvPtr`) so closures keep their defining scope alive.
class Environment : public std::enable_shared_from_this<Environment> {
public:
    explicit Environment(EnvPtr parent = nullptr, bool isStandardLibrary = false);

    [[nodiscard]] static EnvPtr create(EnvPtr parent = nullptr, bool isStandardLibrary = false);

    /// Declares a new variable in this scope. Throws VariableAlreadyExistsException if the name is taken here.
    void define(const std::string& name, const ValuePtr& value, bool isMutable = true);
    /// Assigns to the nearest scope that declares `name`.
    void assign(const std::string& name, const ValuePtr& value);
    /// Throws if `name` could not be assigned to (undefined or constant), without assigning.
    void checkAssignable(const std::string& name) const;
    void assignLocal(const std::string& name, const ValuePtr& value);

    [[nodiscard]] ValuePtr get(const std::string& name) const;
    [[nodiscard]] ValuePtr getLocal(const std::string& name) const;

    [[nodiscard]] bool hasLocal(const std::string& name) const { return m_variables.contains(name); }
    [[nodiscard]] const EnvPtr& parent() const { return m_parent; }
    [[nodiscard]] bool isStandardLibrary() const { return m_isStandardLibrary; }

    /// Names declared in this scope, in declaration order.
    [[nodiscard]] const std::vector<std::string>& names() const { return m_order; }
    [[nodiscard]] const Variable* findLocal(const std::string& name) const;

private:
    EnvPtr m_parent;
    std::unordered_map<std::string, Variable> m_variables;
    std::vector<std::string> m_order;
    bool m_isStandardLibrary;
};

} // namespace falx::runtime
