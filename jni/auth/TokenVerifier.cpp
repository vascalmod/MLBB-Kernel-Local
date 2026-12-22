#include "TokenVerifier.h"
#include "Trust.h"
#include "../utils/json.hpp"
#include <openssl/evp.h>
#include <openssl/pem.h>
#include <openssl/bio.h>
#include <ctime>

using json = nlohmann::json;

bool TokenVerifier::B64uDecode(const std::string& in, std::string& out) {
    std::string b = in;
    for (char& c : b) {
        if (c == '-') c = '+';
        else if (c == '_') c = '/';
    }
    while (b.size() % 4) b += '=';
    out.assign((b.size() / 4) * 3, '\0');
    int n = EVP_DecodeBlock(reinterpret_cast<unsigned char*>(&out[0]),
                            reinterpret_cast<const unsigned char*>(b.data()), (int)b.size());
    if (n < 0) return false;
    // EVP_DecodeBlock counts padding as bytes — strip them.
    size_t pad = 0;
    if (b.size() >= 2 && b[b.size() - 1] == '=') pad++;
    if (b.size() >= 2 && b[b.size() - 2] == '=') pad++;
    out.resize(n - pad);
    return true;
}

bool TokenVerifier::Ed25519Verify(const std::string& msg, const std::string& sig) {
    if (sig.size() != 64) return false;
    std::string pub = Trust::PubKey();
    BIO* bio = BIO_new_mem_buf(pub.data(), (int)pub.size());
    if (!bio) return false;
    EVP_PKEY* pkey = PEM_read_bio_PUBKEY(bio, nullptr, nullptr, nullptr);
    BIO_free(bio);
    if (!pkey) return false;
    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    bool ok = false;
    if (ctx && EVP_DigestVerifyInit(ctx, nullptr, nullptr, nullptr, pkey) == 1) {
        ok = EVP_DigestVerify(ctx, reinterpret_cast<const unsigned char*>(sig.data()), sig.size(),
                              reinterpret_cast<const unsigned char*>(msg.data()), msg.size()) == 1;
    }
    EVP_MD_CTX_free(ctx);
    EVP_PKEY_free(pkey);
    return ok;
}

bool TokenVerifier::Verify(const std::string& token, uint64_t uid, TokenClaims* out) {
    size_t p1 = token.find('.');
    size_t p2 = token.find('.', p1 + 1);
    if (p1 == std::string::npos || p2 == std::string::npos) return false;
    if (token.compare(0, p1, "v1") != 0) return false;
    std::string payload, sig;
    if (!B64uDecode(token.substr(p1 + 1, p2 - p1 - 1), payload)) return false;
    if (!B64uDecode(token.substr(p2 + 1), sig)) return false;
    if (!Ed25519Verify(payload, sig)) return false;
    try {
        json j = json::parse(payload);
        TokenClaims c;
        c.jti = j.value("jti", "");
        c.uid = j.value("uid", 0ULL);
        // key_id is opaque (kuuid string these days, int before) — accept both shapes.
        if (j.contains("key_id")) {
            if (j["key_id"].is_string()) c.key_id = j["key_id"].get<std::string>();
            else c.key_id = std::to_string(j.value("key_id", 0LL));
        }
        c.build = j.value("build", "");
        c.over = j.value("over", "");
        c.exp = j.value("exp", 0LL);
        if (c.jti.empty() || c.uid == 0 || c.exp == 0) return false;
        if (c.uid != uid) return false; // copied-token kill
        if ((int64_t)std::time(nullptr) > c.exp + 300) return false; // 5-min skew grace
        if (out) *out = c;
        return true;
    } catch (...) {
        return false;
    }
}
