#pragma once

#include <memory>
#include <unordered_map>

#include "../objects/FalxValue.h"
#include "../functions/Callable.h"
#include "StructDefinition.h"

namespace falx::runtime {

/// An instance of a user-declared struct. Fields live in a private scope that
/// the instance's methods close over, so a method can use a field by bare name.
class FalxStruct final : public FalxValue {
public:
    explicit FalxStruct(std::shared_ptr<const StructDefinition> definition);

    [[nodiscard]] ValuePtr get(const std::string& name) override;
    void set(const std::string& name, const ValuePtr& value) override;

    [[nodiscard]] bool equalsValue(const ValuePtr& other) const override;
    [[nodiscard]] std::string getTypeName() const override { return m_definition->name; }
    [[nodiscard]] std::string asString() const override;

    [[nodiscard]] const std::shared_ptr<const StructDefinition>& definition() const { return m_definition; }

private:
    std::shared_ptr<const StructDefinition> m_definition;
    EnvPtr m_environment;
    std::unordered_map<std::string, ValuePtr> m_methods; // methods re-bound to this instance
};

/// What the struct's name evaluates to: calling it builds an instance.
class StructConstructor final : public Callable {
public:
    explicit StructConstructor(std::shared_ptr<const StructDefinition> definition) : m_definition(std::move(definition)) {}

    [[nodiscard]] bool isStrict() const override { return false; }
    [[nodiscard]] std::size_t arity() const override { return m_definition->fields.size(); }
    [[nodiscard]] ValuePtr call(Interpreter& interpreter, ValueList& arguments) override;

    [[nodiscard]] std::string getTypeName() const override { return "struct"; }
    [[nodiscard]] std::string asString() const override { return "<struct " + m_definition->name + ">"; }
    [[nodiscard]] bool equalsValue(const ValuePtr& other) const override;

    [[nodiscard]] const std::shared_ptr<const StructDefinition>& definition() const { return m_definition; }

private:
    std::shared_ptr<const StructDefinition> m_definition;
};

} // namespace falx::runtime
