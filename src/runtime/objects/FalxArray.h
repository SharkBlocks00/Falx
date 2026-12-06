#pragma once

#include "FalxIterable.h"
#include "FalxValue.h"

namespace falx::runtime {

class FalxArray final : public FalxValue, public FalxIterable {
public:
    explicit FalxArray(ValueList values = {}) : m_values(std::move(values)) {}

    [[nodiscard]] ValueList& values() { return m_values; }
    [[nodiscard]] const ValueList& values() const { return m_values; }

    [[nodiscard]] ValuePtr get(const std::string& name) override;
    [[nodiscard]] ValuePtr index(const ValuePtr& index) override;
    void indexAssign(const ValuePtr& key, const ValuePtr& value) override;
    [[nodiscard]] ValueList iterate() const override { return m_values; }

    [[nodiscard]] bool equalsValue(const ValuePtr& other) const override;

    [[nodiscard]] std::string getTypeName() const override { return "array"; }
    [[nodiscard]] std::string asString() const override { return repr(); }
    [[nodiscard]] std::string repr() const override;

    // Operations used by the array methods.
    void push(const ValuePtr& value) { m_values.push_back(value); }
    /// Removes and returns the last element, or null when empty.
    [[nodiscard]] ValuePtr pop();
    void insert(std::int64_t index, const ValuePtr& value);
    [[nodiscard]] ValuePtr remove(std::int64_t index);
    void clear() { m_values.clear(); }
    [[nodiscard]] bool contains(const ValuePtr& value) const;

private:
    /// Converts a possibly negative index to a position, throwing if it is out of range.
    [[nodiscard]] std::size_t position(std::int64_t index) const;

    ValueList m_values;
};

[[nodiscard]] ValuePtr makeArray(ValueList values = {});

} // namespace falx::runtime
