#include "ApiClient.h"
#include "HttpsClient.h"
#include "../utils/json.hpp"
#include "../auth/Trust.h"
#include <functional>

using json = nlohmann::json;

std::string ApiClient::Base() {
    return Trust::Host();
}

std::string ApiClient::Nonce() {
    HttpResult r = HttpsClient::Get(Base() + "/api/nonce");
    if (r.code != 200) {
        return "";
    }
    try {
        return json::parse(r.body).value("nonce", "");
    } catch (...) {
        return "";
    }
}

LoginResult ApiClient::Login(const std::string& licenseKey, uint64_t uid, const std::string& buildTag,
                             const std::string& gameVersion, const std::string& hwid) {
    LoginResult out;
    std::string nonce = Nonce();
    if (nonce.empty()) {
        out.error = "no_nonce";
        return out;
    }
    json req = {{"license_key", licenseKey},
                {"game_uid", uid},
                {"build_tag", buildTag},
                {"game_version", gameVersion},
                {"hwid", hwid},
                {"nonce", nonce}};
    HttpResult r = HttpsClient::PostJson(Base() + "/api/login", req.dump());
    if (!r.error.empty() && r.code == 0) {
        out.error = "network";
        return out;
    }
    try {
        json j = json::parse(r.body);
        if (r.code == 200 && j.contains("token")) {
            out.ok = true;
            out.token = j.value("token", "");
            out.plan = j.value("plan", "");
            out.expires_at = j.value("expires_at", "");
            out.expires_in = j.value("expires_in", 0);
            if (j.contains("seals") && j["seals"].is_object())
                out.sealTrust = j["seals"].value("trust", "");
            if (j.contains("offsets") && j["offsets"].is_object()) {
                out.offsets.version = gameVersion;
                std::function<void(const json&, const std::string&)> flat =
                    [&](const json& n, const std::string& prefix) {
                        for (auto& [k, v] : n.items()) {
                            std::string path = prefix.empty() ? k : prefix + "." + k;
                            if (v.is_object())
                                flat(v, path);
                            else if (v.is_string())
                                out.offsets.values[path] = v.get<std::string>();
                        }
                    };
                flat(j["offsets"], "");
            }
        } else {
            out.error = json::parse(r.body).value("error", "unknown");
        }
    } catch (...) {
        out.error = "bad_response";
    }
    return out;
}

ApiClient::Beat ApiClient::Heartbeat(const std::string& token, uint64_t uid) {
    Beat b;
    json req = {{"token", token}, {"game_uid", uid}, {"seal", Trust::Seal()}};
    HttpResult r = HttpsClient::PostJson(Base() + "/api/heartbeat", req.dump());
    if (!r.error.empty() && r.code == 0) {
        b.error = "network";
        return b;
    }
    try {
        json j = json::parse(r.body);
        b.ok = j.value("ok", false);
        b.freshToken = j.value("token", "");
        b.error = j.value("error", "");
    } catch (...) {
        b.error = "bad_response";
    }
    return b;
}
