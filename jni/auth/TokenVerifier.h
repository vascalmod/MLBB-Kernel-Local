#pragma once
#include <string>
#include "AuthTypes.h"

// Verifies v1.<b64u(payload)>.<b64u(sig)> against the baked public key.
// *OpenSSL 3.0.13 statically linked; Ed25519 one-shot EVP_DigestVerify — no streaming*
class TokenVerifier {
public:
    // Full check: signature + claims.uid == uid + claims.exp within skew. False on ANY defect.
    static bool Verify(const std::string& token, uint64_t uid, TokenClaims* out = nullptr);

private:
    static bool B64uDecode(const std::string& in, std::string& out);
    static bool Ed25519Verify(const std::string& msg, const std::string& sig);
};
