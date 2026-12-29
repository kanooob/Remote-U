#include "crypto.h"

#include <coreinit/time.h>
#include <cstring>

namespace pr_crypto {

namespace {

inline uint32_t rotl32(uint32_t x, uint32_t n) {
    return (x << n) | (x >> (32U - n));
}

int base64Index(char c) {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+') return 62;
    if (c == '/') return 63;
    return -1;
}

} // namespace

// RFC 3174 SHA-1 implementation (independent of mbedTLS API version differences)
std::vector<uint8_t> sha1(const uint8_t* data, size_t len) {
    uint32_t h0 = 0x67452301U;
    uint32_t h1 = 0xEFCDAB89U;
    uint32_t h2 = 0x98BADCFEU;
    uint32_t h3 = 0x10325476U;
    uint32_t h4 = 0xC3D2E1F0U;

    std::vector<uint8_t> msg(data, data + len);
    msg.push_back(0x80U);
    while ((msg.size() % 64U) != 56U) {
        msg.push_back(0x00U);
    }

    uint64_t bitLen = static_cast<uint64_t>(len) * 8ULL;
    for (int i = 7; i >= 0; --i) {
        msg.push_back(static_cast<uint8_t>((bitLen >> (i * 8)) & 0xFFU));
    }

    for (size_t offset = 0; offset < msg.size(); offset += 64U) {
        uint32_t w[80];
        for (int i = 0; i < 16; ++i) {
            size_t idx = offset + static_cast<size_t>(i * 4);
            w[i] = (static_cast<uint32_t>(msg[idx]) << 24) |
                   (static_cast<uint32_t>(msg[idx + 1]) << 16) |
                   (static_cast<uint32_t>(msg[idx + 2]) << 8) |
                   static_cast<uint32_t>(msg[idx + 3]);
        }
        for (int i = 16; i < 80; ++i) {
            w[i] = rotl32(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
        }

        uint32_t a = h0;
        uint32_t b = h1;
        uint32_t c = h2;
        uint32_t d = h3;
        uint32_t e = h4;

        for (int i = 0; i < 80; ++i) {
            uint32_t f = 0;
            uint32_t k = 0;
            if (i < 20) {
                f = (b & c) | ((~b) & d);
                k = 0x5A827999U;
            } else if (i < 40) {
                f = b ^ c ^ d;
                k = 0x6ED9EBA1U;
            } else if (i < 60) {
                f = (b & c) | (b & d) | (c & d);
                k = 0x8F1BBCDCU;
            } else {
                f = b ^ c ^ d;
                k = 0xCA62C1D6U;
            }

            uint32_t temp = rotl32(a, 5) + f + e + k + w[i];
            e = d;
            d = c;
            c = rotl32(b, 30);
            b = a;
            a = temp;
        }

        h0 += a;
        h1 += b;
        h2 += c;
        h3 += d;
        h4 += e;
    }

    std::vector<uint8_t> digest(20, 0);
    uint32_t words[5] = {h0, h1, h2, h3, h4};
    for (int i = 0; i < 5; ++i) {
        digest[i * 4 + 0] = static_cast<uint8_t>((words[i] >> 24) & 0xFFU);
        digest[i * 4 + 1] = static_cast<uint8_t>((words[i] >> 16) & 0xFFU);
        digest[i * 4 + 2] = static_cast<uint8_t>((words[i] >> 8) & 0xFFU);
        digest[i * 4 + 3] = static_cast<uint8_t>(words[i] & 0xFFU);
    }
    return digest;
}

// RFC 2104 HMAC-SHA1
std::vector<uint8_t> hmacSha1(const uint8_t* key, size_t keyLen,
                              const uint8_t* msg, size_t msgLen) {
    constexpr size_t kBlockSize = 64;
    uint8_t keyBlock[kBlockSize];
    std::memset(keyBlock, 0, sizeof(keyBlock));

    if (keyLen > kBlockSize) {
        auto hashed = sha1(key, keyLen);
        std::memcpy(keyBlock, hashed.data(), hashed.size());
    } else if (keyLen > 0) {
        std::memcpy(keyBlock, key, keyLen);
    }

    std::vector<uint8_t> inner;
    inner.reserve(kBlockSize + msgLen);
    for (size_t i = 0; i < kBlockSize; ++i) {
        inner.push_back(static_cast<uint8_t>(keyBlock[i] ^ 0x36U));
    }
    inner.insert(inner.end(), msg, msg + msgLen);
    auto innerHash = sha1(inner.data(), inner.size());

    std::vector<uint8_t> outer;
    outer.reserve(kBlockSize + innerHash.size());
    for (size_t i = 0; i < kBlockSize; ++i) {
        outer.push_back(static_cast<uint8_t>(keyBlock[i] ^ 0x5CU));
    }
    outer.insert(outer.end(), innerHash.begin(), innerHash.end());
    return sha1(outer.data(), outer.size());
}

std::string base64Encode(const uint8_t* data, size_t len) {
    static const char kTable[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    out.reserve(((len + 2U) / 3U) * 4U);

    for (size_t i = 0; i < len; i += 3U) {
        uint32_t v = static_cast<uint32_t>(data[i]) << 16;
        if (i + 1U < len) v |= static_cast<uint32_t>(data[i + 1U]) << 8;
        if (i + 2U < len) v |= static_cast<uint32_t>(data[i + 2U]);

        out.push_back(kTable[(v >> 18) & 0x3FU]);
        out.push_back(kTable[(v >> 12) & 0x3FU]);
        out.push_back((i + 1U < len) ? kTable[(v >> 6) & 0x3FU] : '=');
        out.push_back((i + 2U < len) ? kTable[v & 0x3FU] : '=');
    }
    return out;
}

std::vector<uint8_t> base64Decode(const std::string& input) {
    std::vector<uint8_t> out;
    int val = 0;
    int bits = -8;
    for (char c : input) {
        if (c == '=') break;
        int idx = base64Index(c);
        if (idx < 0) continue;
        val = (val << 6) + idx;
        bits += 6;
        if (bits >= 0) {
            out.push_back(static_cast<uint8_t>((val >> bits) & 0xFF));
            bits -= 8;
        }
    }
    return out;
}

std::string toHexLower(const uint8_t* data, size_t len) {
    static const char kHex[] = "0123456789abcdef";
    std::string out;
    out.reserve(len * 2U);
    for (size_t i = 0; i < len; ++i) {
        out.push_back(kHex[(data[i] >> 4) & 0x0FU]);
        out.push_back(kHex[data[i] & 0x0FU]);
    }
    return out;
}

std::string generateDeviceId(size_t length) {
    static const char kAlphabet[] =
        "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
    const size_t alphaLen = sizeof(kAlphabet) - 1U;
    uint64_t seed = static_cast<uint64_t>(OSGetSystemTick());
    seed ^= (seed << 13);
    seed ^= 0x9E3779B97F4A7C15ULL;

    std::string id;
    id.reserve(length);
    for (size_t i = 0; i < length; ++i) {
        seed = seed * 6364136223846793005ULL + 1442695040888963407ULL;
        id.push_back(kAlphabet[(seed >> 33) % alphaLen]);
    }
    return id;
}

} // namespace pr_crypto
