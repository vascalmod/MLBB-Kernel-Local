#include "Trust.h"
#include "../utils/obfuscate.h"
#include <openssl/evp.h>
#include <cstdio>

std::string Trust::Host() {
    return std::string(AY_OBFUSCATE("https://vascal-api.vercel.app"));
}

std::string Trust::Pins() {
    // Single literal: adjacent-literal concatenation inside AY misbehaves on some clang builds.
    return std::string(AY_OBFUSCATE("sha256//ED02jY6POswcMjticCshf50ywurppjVGa00Y+Oqf8ho=;sha256//yDu9og255NN5GEf+Bwa9rTrqFQ0EydZ0r1FCh9TdAW4=;sha256//hxqRlPTu1bMS/0DITB1SSu0vd4u/8l8TjPgfaAp63Gc=;sha256//K87oWBWM9UZfyddvDfoxL+8lpNyoUB2ptGtn0fv6G2Q="));
}

std::string Trust::PubKey() {
    // Byte-identical to the previous TokenKey.h contents (junk first line included).
    return std::string(AY_OBFUSCATE(
        "TOKEN_PUBKEY\n"
        "-----BEGIN PUBLIC KEY-----\n"
        "MCowBQYDK2VwAyEAF+R06aAQR7Q0lh9rYEDn+UlELeiBExwi6UkqRhzxtC0=\n"
        "-----END PUBLIC KEY-----"));
}

std::string Trust::Seal() {
    std::string all = Host() + Pins() + PubKey();
    unsigned char md[32];
    unsigned int len = 0;
    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    if (ctx) {
        if (EVP_DigestInit_ex(ctx, EVP_sha256(), nullptr) == 1) {
            EVP_DigestUpdate(ctx, all.data(), all.size());
            EVP_DigestFinal_ex(ctx, md, &len);
        }
        EVP_MD_CTX_free(ctx);
    }
    if (len != 32) return "";
    char hex[65];
    for (int i = 0; i < 32; i++) snprintf(hex + i * 2, 3, "%02x", md[i]);
    return std::string(hex, 64);
}
