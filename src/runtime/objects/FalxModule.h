#pragma once

#include <string>
#include <utility>

#include "FalxValue.h"

namespace falx::runtime {

/// A loaded module: its exported names live in `environment`.
class FalxModule final : public FalxValue {
public:
    FalxModule(std::string name, EnvPtr environment) : m_name(std::move(name)), m_environment(std::move(environment)) {}

    [[nodiscard]] const std::string& name() const { return m_name; }
    [[nodiscard]] const EnvPtr& environment() const { return m_environment; }

    [[nodiscard]] ValuePtr get(const std::string& name) override;
    [[nodiscard]] bool equalsValue(const ValuePtr& other) const override;
    [[nodiscard]] std::string getTypeName() const override { return "module"; }
    [[nodiscard]] std::string asString() const override { return "<module '" + m_name + "'>"; }

private:
    std::string m_name;
    EnvPtr m_environment;
};

} // namespace falx::runtime
