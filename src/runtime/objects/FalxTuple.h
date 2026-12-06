#pragma once

#include "FalxIterable.h"
#include "FalxValue.h"

namespace falx::runtime {


class FalxTuple final : public FalxValue, public FalxIterable {
public:
    explicit FalxTuple(ValueList values = {}) : m_values(std::move(values)) {}

    [[nodiscard]] const ValueList& values() const {
        return m_values;
    }

    [[nodiscard]] ValuePtr get(const std::string& name) override;
    [[nodiscard]] ValuePtr index(const ValuePtr& index) override;
    void indexAssign(const ValuePtr& key, const ValuePtr& value) override;
    void set(const std::string& name, const ValuePtr& value) override;
    [[nodiscard]] ValueList iterate() const override {
        return m_values;
    }

    [[nodiscard]] bool equalsValue(const ValuePtr& other) const override;
    [[nodiscard]] bool isHashable() const override;
    [[nodiscard]] std::size_t hash() const override;

    [[nodiscard]] std::string getTypeName() const override {
        return "tuple";
    }
    [[nodiscard]] std::string asString() const override {
        return repr();
    }
    [[nodiscard]] std::string repr() const override;

private:
    ValueList m_values;
};

[[nodiscard]] ValuePtr makeTuple(ValueList values);

} // namespace falx::runtime
