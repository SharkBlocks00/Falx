#pragma once

#include "FalxValue.h"

namespace falx::runtime {

class FalxBoolean final : public FalxValue {
public:
    explicit FalxBoolean(const bool value) : m_value(value) {}

    [[nodiscard]] bool value() const { return m_value; }

    [[nodiscard]] bool equalsValue(const ValuePtr& other) const override;
    [[nodiscard]] bool isHashable() const override {
        return true;
    }
    [[nodiscard]] std::size_t hash() const override {
        return m_value ? 0x74727565U : 0x66616c73U;
    }
    [[nodiscard]] std::string getTypeName() const override {
        return "boolean";
    }
    [[nodiscard]] std::string asString() const override {
        return m_value ? "true" : "false";
    }
    [[nodiscard]] std::int64_t asInt() const override {
        return m_value ? 1 : 0;
    }
    [[nodiscard]] double asDouble() const override {
        return m_value ? 1.0 : 0.0;
    }
    [[nodiscard]] bool asBool() const override {
        return m_value;
    }

private:
    bool m_value;
};

[[nodiscard]] ValuePtr makeBoolean(bool value);

} // namespace falx::runtime
