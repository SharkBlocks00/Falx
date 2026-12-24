//
// Created by SharkBlocks00 on 12/24/2026.
// Copyright (c) Sharx All rights reserved.
//

#pragma once
#include <ranges>
#include <vector>

namespace falx::runtime {
class CycleGuard {
public:
    explicit CycleGuard(const void* a, const void* b = nullptr) : m_key{a, b} {
        m_seen = std::ranges::find(active(), m_key) != active().end();
        if (!m_seen) {
            active().push_back(m_key);
        }
    }

    ~CycleGuard() {
        if (!m_seen) {
            active().pop_back();
        }
    }
    [[nodiscard]] bool seen() const { return m_seen; }

private:
    using Key = std::pair<const void*, const void*>;
    static std::vector<Key>& active() {
        thread_local std::vector<Key> keys;
        return keys;
    }
    Key m_key;
    bool m_seen = false;
};

} //FALX_CYCLEGUARD_H