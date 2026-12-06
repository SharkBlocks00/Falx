#pragma once

#include "FalxIterable.h"
#include "FalxValue.h"

namespace falx::runtime {

class FalxString final : public FalxValue, public FalxIterable {
public:
    explicit FalxString(std::string value) : m_value(std::move(value)) {}

    [[nodiscard]] const std::string& value() const {
        return m_value;
    }

    [[nodiscard]] ValuePtr get(const std::string& name) override;
    [[nodiscard]] ValuePtr index(const ValuePtr& index) override;
    [[nodiscard]] ValuePtr add(const ValuePtr& other) override;
    [[nodiscard]] ValueList iterate() const override;

    [[nodiscard]] bool equalsValue(const ValuePtr& other) const override;
    [[nodiscard]] bool isHashable() const override {
        return true;
    }
    [[nodiscard]] std::size_t hash() const override;

    [[nodiscard]] std::string getTypeName() const override {
        return "string";
    }
    [[nodiscard]] std::string asString() const override {
        return m_value;
    }
    [[nodiscard]] std::string repr() const override {
        return "\"" + m_value + "\"";
    }
    [[nodiscard]] std::int64_t asInt() const override;
    [[nodiscard]] double asDouble() const override;
    [[nodiscard]] bool asBool() const override;

private:
    std::string m_value;
};

[[nodiscard]] ValuePtr makeString(std::string value);

} // namespace falx::runtime
