#pragma once

#include <unordered_map>
#include <utility>
#include <vector>

#include "FalxIterable.h"
#include "FalxValue.h"

namespace falx::runtime {

/// A hash map that remembers insertion order (like Python's dict).
class FalxMap final : public FalxValue, public FalxIterable {
public:
    using Entry = std::pair<ValuePtr, ValuePtr>;

    explicit FalxMap(std::vector<Entry> entries = {});

    [[nodiscard]] ValuePtr get(const std::string& name) override;
    void set(const std::string& name, const ValuePtr& value) override;
    [[nodiscard]] ValuePtr index(const ValuePtr& index) override;
    void indexAssign(const ValuePtr& key, const ValuePtr& value) override;
    [[nodiscard]] ValueList iterate() const override { return valuesList(); }

    [[nodiscard]] bool equalsValue(const ValuePtr& other) const override;

    [[nodiscard]] std::string getTypeName() const override { return "map"; }
    [[nodiscard]] std::string asString() const override { return repr(); }
    [[nodiscard]] std::string repr() const override;

    // Operations used by the map methods.
    [[nodiscard]] std::size_t size() const { return m_entries.size(); }
    [[nodiscard]] bool empty() const { return m_entries.empty(); }
    [[nodiscard]] const std::vector<Entry>& entries() const { return m_entries; }
    [[nodiscard]] bool contains(const ValuePtr& key) const;
    /// Returns the value stored under `key`, or nullptr when absent. Throws if `key` is unhashable.
    [[nodiscard]] ValuePtr find(const ValuePtr& key) const;
    void put(const ValuePtr& key, const ValuePtr& value);
    /// Removes `key`; throws MapIndexInvalidException when absent.
    void remove(const ValuePtr& key);
    void clear();
    [[nodiscard]] ValueList keysList() const;
    [[nodiscard]] ValueList valuesList() const;
    [[nodiscard]] std::vector<Entry> copyEntries() const { return m_entries; }

private:
    void rebuildIndex();
    static void requireHashable(const ValuePtr& key);

    std::vector<Entry> m_entries;
    std::unordered_map<ValuePtr, std::size_t, ValueHash, ValueEqual> m_index;
};

[[nodiscard]] ValuePtr makeMap(std::vector<FalxMap::Entry> entries = {});

} // namespace falx::runtime
