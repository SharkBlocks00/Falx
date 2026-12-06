#include "PythonRandom.h"

#include <algorithm>
#include <random>

namespace falx::modules {

namespace {

// ---- SHA-512 (needed because Python seeds string seeds with the text plus its SHA-512 digest) ----

constexpr std::array<std::uint64_t, 80> kSha512K = {
    0x428a2f98d728ae22ULL, 0x7137449123ef65cdULL, 0xb5c0fbcfec4d3b2fULL, 0xe9b5dba58189dbbcULL, 0x3956c25bf348b538ULL,
    0x59f111f1b605d019ULL, 0x923f82a4af194f9bULL, 0xab1c5ed5da6d8118ULL, 0xd807aa98a3030242ULL, 0x12835b0145706fbeULL,
    0x243185be4ee4b28cULL, 0x550c7dc3d5ffb4e2ULL, 0x72be5d74f27b896fULL, 0x80deb1fe3b1696b1ULL, 0x9bdc06a725c71235ULL,
    0xc19bf174cf692694ULL, 0xe49b69c19ef14ad2ULL, 0xefbe4786384f25e3ULL, 0x0fc19dc68b8cd5b5ULL, 0x240ca1cc77ac9c65ULL,
    0x2de92c6f592b0275ULL, 0x4a7484aa6ea6e483ULL, 0x5cb0a9dcbd41fbd4ULL, 0x76f988da831153b5ULL, 0x983e5152ee66dfabULL,
    0xa831c66d2db43210ULL, 0xb00327c898fb213fULL, 0xbf597fc7beef0ee4ULL, 0xc6e00bf33da88fc2ULL, 0xd5a79147930aa725ULL,
    0x06ca6351e003826fULL, 0x142929670a0e6e70ULL, 0x27b70a8546d22ffcULL, 0x2e1b21385c26c926ULL, 0x4d2c6dfc5ac42aedULL,
    0x53380d139d95b3dfULL, 0x650a73548baf63deULL, 0x766a0abb3c77b2a8ULL, 0x81c2c92e47edaee6ULL, 0x92722c851482353bULL,
    0xa2bfe8a14cf10364ULL, 0xa81a664bbc423001ULL, 0xc24b8b70d0f89791ULL, 0xc76c51a30654be30ULL, 0xd192e819d6ef5218ULL,
    0xd69906245565a910ULL, 0xf40e35855771202aULL, 0x106aa07032bbd1b8ULL, 0x19a4c116b8d2d0c8ULL, 0x1e376c085141ab53ULL,
    0x2748774cdf8eeb99ULL, 0x34b0bcb5e19b48a8ULL, 0x391c0cb3c5c95a63ULL, 0x4ed8aa4ae3418acbULL, 0x5b9cca4f7763e373ULL,
    0x682e6ff3d6b2b8a3ULL, 0x748f82ee5defb2fcULL, 0x78a5636f43172f60ULL, 0x84c87814a1f0ab72ULL, 0x8cc702081a6439ecULL,
    0x90befffa23631e28ULL, 0xa4506cebde82bde9ULL, 0xbef9a3f7b2c67915ULL, 0xc67178f2e372532bULL, 0xca273eceea26619cULL,
    0xd186b8c721c0c207ULL, 0xeada7dd6cde0eb1eULL, 0xf57d4f7fee6ed178ULL, 0x06f067aa72176fbaULL, 0x0a637dc5a2c898a6ULL,
    0x113f9804bef90daeULL, 0x1b710b35131c471bULL, 0x28db77f523047d84ULL, 0x32caab7b40c72493ULL, 0x3c9ebe0a15c9bebcULL,
    0x431d67c49c100d4cULL, 0x4cc5d4becb3e42b6ULL, 0x597f299cfc657e2aULL, 0x5fcb6fab3ad6faecULL, 0x6c44198c4a475817ULL};

std::uint64_t rotr(const std::uint64_t x, const unsigned n) { return (x >> n) | (x << (64 - n)); }

std::array<std::uint8_t, 64> sha512(const std::string& message) {
    std::array<std::uint64_t, 8> h = {0x6a09e667f3bcc908ULL, 0xbb67ae8584caa73bULL, 0x3c6ef372fe94f82bULL, 0xa54ff53a5f1d36f1ULL,
                                      0x510e527fade682d1ULL, 0x9b05688c2b3e6c1fULL, 0x1f83d9abfb41bd6bULL, 0x5be0cd19137e2179ULL};

    std::string data = message;
    data.push_back(static_cast<char>(0x80));
    while (data.size() % 128 != 112) { data.push_back('\0'); }
    for (int i = 0; i < 8; ++i) { data.push_back('\0'); }  // upper 64 bits of the 128-bit length
    const std::uint64_t bitLength = static_cast<std::uint64_t>(message.size()) * 8;
    for (int i = 7; i >= 0; --i) { data.push_back(static_cast<char>((bitLength >> (i * 8)) & 0xFF)); }

    for (std::size_t offset = 0; offset < data.size(); offset += 128) {
        std::array<std::uint64_t, 80> w{};
        for (std::size_t i = 0; i < 16; ++i) {
            std::uint64_t value = 0;
            for (std::size_t j = 0; j < 8; ++j) { value = (value << 8) | static_cast<unsigned char>(data[offset + i * 8 + j]); }
            w[i] = value;
        }
        for (std::size_t i = 16; i < 80; ++i) {
            const std::uint64_t s0 = rotr(w[i - 15], 1) ^ rotr(w[i - 15], 8) ^ (w[i - 15] >> 7);
            const std::uint64_t s1 = rotr(w[i - 2], 19) ^ rotr(w[i - 2], 61) ^ (w[i - 2] >> 6);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }

        auto [a, b, c, d, e, f, g, hh] = h;
        for (std::size_t i = 0; i < 80; ++i) {
            const std::uint64_t S1 = rotr(e, 14) ^ rotr(e, 18) ^ rotr(e, 41);
            const std::uint64_t ch = (e & f) ^ (~e & g);
            const std::uint64_t t1 = hh + S1 + ch + kSha512K[i] + w[i];
            const std::uint64_t S0 = rotr(a, 28) ^ rotr(a, 34) ^ rotr(a, 39);
            const std::uint64_t maj = (a & b) ^ (a & c) ^ (b & c);
            const std::uint64_t t2 = S0 + maj;
            hh = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
        }
        h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
    }

    std::array<std::uint8_t, 64> digest{};
    for (std::size_t i = 0; i < 8; ++i) {
        for (std::size_t j = 0; j < 8; ++j) { digest[i * 8 + j] = static_cast<std::uint8_t>((h[i] >> (56 - j * 8)) & 0xFF); }
    }
    return digest;
}

constexpr std::size_t kM = 397;
constexpr std::uint32_t kMatrixA = 0x9908b0dfU;
constexpr std::uint32_t kUpperMask = 0x80000000U;
constexpr std::uint32_t kLowerMask = 0x7fffffffU;

} // namespace

PythonRandom::PythonRandom() { seedFromEntropy(); }

void PythonRandom::initGenrand(const std::uint32_t seed) {
    m_words[0] = seed;
    for (std::size_t i = 1; i < kStateSize; ++i) {
        m_words[i] = 1812433253U * (m_words[i - 1] ^ (m_words[i - 1] >> 30)) + static_cast<std::uint32_t>(i);
    }
    m_index = kStateSize;
}

void PythonRandom::initByArray(const std::vector<std::uint32_t>& key) {
    initGenrand(19650218U);
    std::size_t i = 1;
    std::size_t j = 0;
    for (std::size_t k = std::max(kStateSize, key.size()); k > 0; --k) {
        m_words[i] = (m_words[i] ^ ((m_words[i - 1] ^ (m_words[i - 1] >> 30)) * 1664525U)) + key[j] + static_cast<std::uint32_t>(j);
        ++i; ++j;
        if (i >= kStateSize) { m_words[0] = m_words[kStateSize - 1]; i = 1; }
        if (j >= key.size()) { j = 0; }
    }
    for (std::size_t k = kStateSize - 1; k > 0; --k) {
        m_words[i] = (m_words[i] ^ ((m_words[i - 1] ^ (m_words[i - 1] >> 30)) * 1566083941U)) - static_cast<std::uint32_t>(i);
        ++i;
        if (i >= kStateSize) { m_words[0] = m_words[kStateSize - 1]; i = 1; }
    }
    m_words[0] = 0x80000000U;
    m_index = kStateSize;
}

void PythonRandom::seedFromEntropy() {
    std::random_device device;
    std::vector<std::uint32_t> key;
    for (int i = 0; i < 8; ++i) { key.push_back(device()); }
    initByArray(key);
}

void PythonRandom::seedInteger(std::uint64_t magnitude) {
    std::vector<std::uint32_t> key;
    do {
        key.push_back(static_cast<std::uint32_t>(magnitude & 0xFFFFFFFFULL));
        magnitude >>= 32;
    } while (magnitude != 0);
    initByArray(key);
}

void PythonRandom::seedString(const std::string& text) {
    // Python: int.from_bytes(text_bytes + sha512(text_bytes), "big"), then the key is its 32-bit words, least significant first.
    std::string bytes = text;
    for (const auto b : sha512(text)) { bytes.push_back(static_cast<char>(b)); }

    std::vector<std::uint32_t> key;
    for (std::size_t end = bytes.size(); end > 0;) {
        const std::size_t start = end >= 4 ? end - 4 : 0;
        std::uint32_t word = 0;
        for (std::size_t i = start; i < end; ++i) { word = (word << 8) | static_cast<unsigned char>(bytes[i]); }
        key.push_back(word);
        end = start;
    }
    while (key.size() > 1 && key.back() == 0) { key.pop_back(); }
    initByArray(key);
}

std::uint32_t PythonRandom::nextWord() {
    static constexpr std::uint32_t mag01[2] = {0U, kMatrixA};

    if (m_index >= kStateSize) {
        std::size_t k = 0;
        for (; k < kStateSize - kM; ++k) {
            const std::uint32_t y = (m_words[k] & kUpperMask) | (m_words[k + 1] & kLowerMask);
            m_words[k] = m_words[k + kM] ^ (y >> 1) ^ mag01[y & 1U];
        }
        for (; k < kStateSize - 1; ++k) {
            const std::uint32_t y = (m_words[k] & kUpperMask) | (m_words[k + 1] & kLowerMask);
            m_words[k] = m_words[k + kM - kStateSize] ^ (y >> 1) ^ mag01[y & 1U];
        }
        const std::uint32_t y = (m_words[kStateSize - 1] & kUpperMask) | (m_words[0] & kLowerMask);
        m_words[kStateSize - 1] = m_words[kM - 1] ^ (y >> 1) ^ mag01[y & 1U];
        m_index = 0;
    }

    std::uint32_t y = m_words[m_index++];
    y ^= (y >> 11);
    y ^= (y << 7) & 0x9d2c5680U;
    y ^= (y << 15) & 0xefc60000U;
    y ^= (y >> 18);
    return y;
}

double PythonRandom::random() {
    const std::uint32_t a = nextWord() >> 5;
    const std::uint32_t b = nextWord() >> 6;
    return (static_cast<double>(a) * 67108864.0 + static_cast<double>(b)) * (1.0 / 9007199254740992.0);
}

std::uint64_t PythonRandom::getRandBits(const unsigned bits) {
    if (bits == 0) { return 0; }
    if (bits <= 32) { return nextWord() >> (32 - bits); }
    // 33..64 bits: the first word supplies the low 32 bits, the second the rest.
    const std::uint64_t low = nextWord();
    const std::uint64_t high = nextWord() >> (64 - bits);
    return low | (high << 32);
}

std::uint64_t PythonRandom::randBelow(const std::uint64_t n) {
    if (n == 0) { return 0; }
    unsigned bits = 0;
    for (std::uint64_t t = n; t != 0; t >>= 1) { ++bits; }
    std::uint64_t r = getRandBits(bits);
    while (r >= n) { r = getRandBits(bits); }
    return r;
}

std::int64_t PythonRandom::randomInt(const std::int64_t low, const std::int64_t high) {
    const std::uint64_t width = static_cast<std::uint64_t>(high) - static_cast<std::uint64_t>(low) + 1;
    const std::uint64_t offset = width == 0 ? getRandBits(64) : randBelow(width);
    return static_cast<std::int64_t>(static_cast<std::uint64_t>(low) + offset);
}

PythonRandom::State PythonRandom::getState() const {
    State state;
    state.words = m_words;
    state.index = m_index;
    return state;
}

void PythonRandom::setState(const State& state) {
    m_words = state.words;
    m_index = state.index;
}

PythonRandom& globalRandom() {
    static PythonRandom instance;
    return instance;
}

} // namespace falx::modules
