#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string>
#include <string.h>

namespace StrGuard {

static constexpr uint32_t kSeed0 = 0xB7E15163u;
static constexpr uint32_t kSeed1 = 0x6C62272Eu;
static constexpr uint32_t kSeed2 = 0x9E3779B9u;
static constexpr uint32_t kSeed3 = 0x517CC1B7u;
static constexpr uint32_t kSeed4 = 0xA5318D3Fu;
static constexpr uint32_t kSeed5 = 0xC2B4F87Eu;

static constexpr uint32_t _sg_sbox[16] = {
    0x7Fu, 0xA3u, 0x5Cu, 0xE8u,
    0x21u, 0xD4u, 0x9Bu, 0x46u,
    0xF0u, 0x13u, 0x67u, 0xBEu,
    0xC5u, 0x38u, 0x8Du, 0x72u
};

static constexpr uint8_t _sg_sbox_byte(uint8_t nibble) {
    return (uint8_t)(_sg_sbox[nibble & 0xFu]);
}

static constexpr uint32_t _sg_key(size_t i) {
    uint32_t a = kSeed0 ^ (uint32_t)(i * 0x6D2B5A93u);
    uint32_t b = kSeed1 ^ (uint32_t)(i * 0xC7A3F1D5u);
    uint32_t c = kSeed2 ^ (uint32_t)((i >> 2) * 0x4B39E70Fu);
    uint32_t d = kSeed3 ^ (uint32_t)((i ^ (i >> 3)) * 0x8F1E6D4Bu);
    a ^= b >> 7;
    b ^= c << 5;
    c ^= d >> 11;
    d ^= a << 3;
    a += d;
    b ^= (a >> 9) | (a << 23);
    c += b;
    d ^= (c >> 5) | (c << 27);
    return a ^ b ^ c ^ d;
}

static constexpr uint32_t _sg_key2(size_t i) {
    uint32_t a = kSeed4 ^ (uint32_t)(i * 0xE1F53C7Bu);
    uint32_t b = kSeed5 ^ (uint32_t)(i * 0x3D9A62F1u);
    uint32_t c = kSeed2 ^ (uint32_t)((i + 1u) * 0x71B4C8A3u);
    uint32_t d = kSeed0 ^ (uint32_t)((i ^ (i >> 4)) * 0xB29E5D1Fu);
    a ^= c >> 5;
    b ^= d << 9;
    c ^= a >> 13;
    d ^= b << 7;
    c += a;
    b ^= (c >> 11) | (c << 21);
    a += d;
    d ^= (a >> 7) | (a << 25);
    return a ^ b ^ c ^ d;
}

static constexpr uint8_t _sg_enc_byte(uint8_t ch, size_t i) {
    uint32_t k = _sg_key(i);
    uint8_t k0 = (uint8_t)(k & 0xFFu);
    uint8_t k1 = (uint8_t)((k >> 8) & 0xFFu);
    uint8_t k2 = (uint8_t)((k >> 16) & 0xFFu);
    uint8_t k3 = (uint8_t)((k >> 24) & 0xFFu);
    uint8_t sv = _sg_sbox_byte(k0 >> 4);
    uint8_t v = ch;
    v ^= k0;
    v = (uint8_t)((v << 3) | (v >> 5));
    v ^= k1;
    v += sv;
    v ^= k2;
    v = (uint8_t)((v >> 2) | (v << 6));
    v ^= k3;
    uint32_t k2nd = _sg_key2(i);
    uint8_t p0 = (uint8_t)(k2nd & 0xFFu);
    uint8_t p1 = (uint8_t)((k2nd >> 16) & 0xFFu);
    v ^= p0;
    v = (uint8_t)((v << 5) | (v >> 3));
    v ^= p1;
    return v;
}

static inline uint8_t _sg_dec_byte(uint8_t enc, size_t i) {
    uint32_t k2nd = _sg_key2(i);
    uint8_t p0 = (uint8_t)(k2nd & 0xFFu);
    uint8_t p1 = (uint8_t)((k2nd >> 16) & 0xFFu);
    uint8_t v = enc;
    v ^= p1;
    v = (uint8_t)((v >> 5) | (v << 3));
    v ^= p0;
    uint32_t k = _sg_key(i);
    uint8_t k0 = (uint8_t)(k & 0xFFu);
    uint8_t k1 = (uint8_t)((k >> 8) & 0xFFu);
    uint8_t k2 = (uint8_t)((k >> 16) & 0xFFu);
    uint8_t k3 = (uint8_t)((k >> 24) & 0xFFu);
    uint8_t sv = _sg_sbox_byte(k0 >> 4);
    v ^= k3;
    v = (uint8_t)((v << 2) | (v >> 6));
    v ^= k2;
    v -= sv;
    v ^= k1;
    v = (uint8_t)((v >> 3) | (v << 5));
    v ^= k0;
    return v;
}

template<size_t N>
struct EncStr {
    uint8_t data[N]{};
    constexpr EncStr() = default;
};

template<size_t N>
static constexpr EncStr<N> encrypt(const char (&src)[N]) {
    EncStr<N> out;
    for (size_t i = 0; i < N; ++i) {
        out.data[i] = _sg_enc_byte((uint8_t)src[i], i);
    }
    return out;
}

template<size_t N>
static inline std::string decrypt(const EncStr<N>& enc) {
    std::string out;
    out.resize(N - 1);
    for (size_t i = 0; i < N - 1; ++i) {
        out[i] = (char)_sg_dec_byte(enc.data[i], i);
    }
    return out;
}

template<size_t N>
static inline void decrypt_zero(const EncStr<N>& enc, char* buf, size_t bufLen) {
    size_t copyLen = (N - 1 < bufLen - 1) ? N - 1 : bufLen - 1;
    for (size_t i = 0; i < copyLen; ++i) {
        buf[i] = (char)_sg_dec_byte(enc.data[i], i);
    }
    buf[copyLen] = '\0';
}

static inline void zero_string(std::string& s) {
    if (!s.empty()) {
        volatile char* p = &s[0];
        for (size_t i = 0; i < s.size(); ++i) p[i] = '\0';
        s.clear();
    }
}

}

#define SG_ENCRYPT(s) \
    ([]() -> std::string { \
        static constexpr auto _enc = StrGuard::encrypt(s); \
        return StrGuard::decrypt(_enc); \
    }())

#define SG_ENCRYPT_BUF(s, buf, bufLen) \
    do { \
        static constexpr auto _enc = StrGuard::encrypt(s); \
        StrGuard::decrypt_zero(_enc, buf, bufLen); \
    } while(0)
