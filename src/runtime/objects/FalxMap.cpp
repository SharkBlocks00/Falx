#include "FalxMap.h"

#include <ranges>

#include "../../diagnostics/exceptions/FalxException.h"
#include "../../diagnostics/exceptions/runtime/IndexExceptions.h"
#include "../methods/Methods.h"
#include "FalxNull.h"
#include "FalxNumber.h"
#include "FalxString.h"

namespace falx::runtime {

using namespace diagnostics;

FalxMap::FalxMap(const std::vector<Entry>& entries) {
    for (const Entry& entry : entries) { put(entry.first, entry.second); }
}

void FalxMap::requireHashable(const ValuePtr& key) {
    if (!key) {
        throw std::runtime_error("Null map key");
    }

    if (!key->isHashable()) {
        throw CannotHashObjectException(
            key->asString(),
            key->getTypeName()
        );
    }
}

void FalxMap::rebuildIndex() {
    m_index.clear();

    for (std::size_t i = 0; i < m_entries.size(); ++i) {
        m_index.emplace(m_entries[i].first, i);
    }
}

bool FalxMap::contains(const ValuePtr& key) const {
    requireHashable(key);
    return m_index.contains(key);
}

ValuePtr FalxMap::find(const ValuePtr& key) const {
    requireHashable(key);
    const auto it = m_index.find(key);

    return it == m_index.end() ? nullptr : m_entries[it->second].second;
}

void FalxMap::put(const ValuePtr& key, const ValuePtr& value) {
    requireHashable(key);

    if (const auto it = m_index.find(key); it != m_index.end()) {
        m_entries[it->second].second = value;
        return;
    }
    m_entries.emplace_back(key, value);
    m_index.emplace(key, m_entries.size() - 1);
}

void FalxMap::remove(const ValuePtr& key) {
    requireHashable(key);
    const auto it = m_index.find(key);

    if (it == m_index.end()) {
        throw MapIndexInvalidException(key->asString(), m_entries.size());
    }

    m_entries.erase(m_entries.begin() + static_cast<std::ptrdiff_t>(it->second));
    rebuildIndex();
}

void FalxMap::clear() {
    m_entries.clear();
    m_index.clear();
}

ValueList FalxMap::keysList() const {
    ValueList keys;
    keys.reserve(m_entries.size());
    for (const auto &key: m_entries | std::views::keys) {
        keys.push_back(key);
    }

    return keys;
}

ValueList FalxMap::valuesList() const {
    ValueList values;
    values.reserve(m_entries.size());
    for (const Entry& entry : m_entries) {
        values.push_back(entry.second);
    }

    return values;
}

ValuePtr FalxMap::get(const std::string& name) {
    if (ValuePtr stored = find(makeString(name))) {
        return stored;
    }
    if (name == "size") {
        return makeNumber(m_entries.size());
    }
    if (auto method = bindMethod(mapMethods(), shared_from_this(), name)) {
        return method;
    }

    return makeNull();
}

void FalxMap::set(const std::string& name, const ValuePtr& value) {
    put(makeString(name), value);
}

ValuePtr FalxMap::index(const ValuePtr& index) {
    ValuePtr stored = find(index);
    return stored ? stored : makeNull();
}

void FalxMap::indexAssign(const ValuePtr& key, const ValuePtr& value) {
    put(key, value);
}

bool FalxMap::equalsValue(const ValuePtr& other) const {
    const auto map = std::dynamic_pointer_cast<const FalxMap>(other);
    if (!map || map->m_entries.size() != m_entries.size()) { return false; }

    for (const auto&[fst, snd] : m_entries) {
        if (const ValuePtr counterpart = map->find(fst); !counterpart || !snd->equalsValue(counterpart)) {
            return false;
        }
    }

    return true;
}

std::string FalxMap::repr() const {
    std::string text = "{";

    for (std::size_t i = 0; i < m_entries.size(); ++i) {
        if (i > 0) { text += ", "; }
        text += m_entries[i].first->repr() + ": " + m_entries[i].second->repr();
    }

    return text + "}";
}

ValuePtr makeMap(const std::vector<FalxMap::Entry>& entries) {
    return std::make_shared<FalxMap>(std::move(entries));
}

} // namespace falx::runtime
