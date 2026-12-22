#pragma once
#include <string>
#include "../auth/AuthTypes.h"

// Shapes /api/* JSON. No verdict logic — AuthSession decides.
class ApiClient {
public:
    static std::string Base(); // https://vascal-api.vercel.app
    static std::string Nonce(); // "" on failure
    static LoginResult Login(const std::string& licenseKey, uint64_t uid, const std::string& buildTag,
                             const std::string& gameVersion, const std::string& hwid);
    // Returns { ok, freshToken, error }. freshToken empty unless server rotated.
    struct Beat {
        bool ok = false;
        std::string freshToken;
        std::string error;
    };
    static Beat Heartbeat(const std::string& token, uint64_t uid);
};
