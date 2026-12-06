// A port of CPython's `random` module core (MT19937 with init_by_array seeding), so that Falx's
// `random` module gives exactly the same numbers and state tuples as the Python implementation.
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace falx::modules {

class PythonRandom {
public:
    static constexpr std::size_t kStateSize = 624;

    PythonRandom();

    /// `random.seed(None)`: seeds from the operating system's entropy.
    void seedFromEntropy();
    /// `random.seed(int)`: the magnitude of the integer is the key (the sign is ignored, as in Python).
    void seedInteger(std::uint64_t magnitude);
    /// `random.seed(str)`: the UTF-8 bytes plus their SHA-512 digest, read as one big integer.
    void seedString(const std::string& text);

    /// `random.random()`: a double in [0, 1) with 53 bits of randomness.
    double random();
    /// `random.randint(low, high)` for 64-bit bounds (low <= high).
    std::int64_t randomInt(std::int64_t low, std::int64_t high);

    struct State {
        std::array<std::uint32_t, kStateSize> words{};
        std::uint32_t index{kStateSize};
    };

    [[nodiscard]] State getState() const;
    void setState(const State& state);

private:
    void initGenrand(std::uint32_t seed);
    void initByArray(const std::vector<std::uint32_t>& key);
    std::uint32_t nextWord();
    std::uint64_t getRandBits(unsigned bits);
    std::uint64_t randBelow(std::uint64_t n);

    std::array<std::uint32_t, kStateSize> m_words{};
    std::uint32_t m_index{kStateSize};
};

/// The process-wide generator used by `_internal::random`.
PythonRandom& globalRandom();

} // namespace falx::modules
