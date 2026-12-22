#include "Updater.h"
#include "HttpsClient.h"
#include "ApiClient.h"
#include "../Version.h"
#include "../utils/json.hpp"
#include <openssl/evp.h>
#include <cstdio>
#include <cctype>
#include <cstring>
#include <dirent.h>
#include <sys/stat.h>

using json = nlohmann::json;

static const char* kLegacyUpdPath = "/data/local/tmp/.vascal_upd"; // one-time hygiene, then gone

static bool SafeTag(const std::string& tag) {
    if (tag.empty() || tag.size() > 64) return false;
    for (unsigned char c : tag) {
        if (!(isalnum(c) || c == '.' || c == '_' || c == '-')) return false;
    }
    return true;
}

Updater::Info Updater::Check(const std::string& tag) {
    Info info;
    HttpResult r = HttpsClient::Get(ApiClient::Base() + "/api/version?tag=" + tag, 15);
    if (r.code != 200) return info;
    try {
        json j = json::parse(r.body);
        info.update = j.value("update", false);
        info.latest = j.value("latest", "");
        info.url = j.value("url", "");
        info.sha256 = j.value("sha256", "");
        info.notes = j.value("notes", "");
        if (info.latest.empty() || info.url.empty() || info.sha256.size() != 64) info.update = false;
    } catch (...) {
        info.update = false;
    }
    return info;
}

static std::string Sha256File(const char* path) {
    FILE* f = fopen(path, "rb");
    if (!f) return "";
    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    if (!ctx) {
        fclose(f);
        return "";
    }
    std::string out;
    if (EVP_DigestInit_ex(ctx, EVP_sha256(), nullptr) == 1) {
        char buf[65536];
        size_t n;
        while ((n = fread(buf, 1, sizeof(buf), f)) > 0) {
            if (EVP_DigestUpdate(ctx, buf, n) != 1) break;
        }
        unsigned char md[32];
        unsigned int len = 0;
        if (EVP_DigestFinal_ex(ctx, md, &len) == 1 && len == 32) {
            char hex[65];
            for (int i = 0; i < 32; i++) snprintf(hex + i * 2, 3, "%02x", md[i]);
            out.assign(hex, 64);
        }
    }
    EVP_MD_CTX_free(ctx);
    fclose(f);
    return out;
}

std::string Updater::Fetch(const Info& info, const std::string& dir) {
    // Production shape: download straight to the versioned name, beside the running binary.
    // No hidden staging, no renames — every version visible in the folder.
    if (!SafeTag(info.latest)) return "";
    std::string base = dir.empty() ? "/data/local/tmp" : dir;
    std::string path = base + "/MLBB-" + std::string(kFileTag) + "-" + info.latest + ".sh";
    remove(kLegacyUpdPath); // one-time hygiene for the old staging name
    // Already there and still true? Boot it, skip the download.
    if (Sha256File(path.c_str()) == info.sha256) {
        chmod(path.c_str(), 0755);
        return path;
    }
    if (!HttpsClient::Download(info.url, path)) {
        remove(path.c_str());
        return "";
    }
    std::string got = Sha256File(path.c_str());
    std::string want = info.sha256;
    for (char& c : want) c = (char)tolower(c);
    if (got.empty() || got != want) {
        remove(path.c_str());
        return "";
    }
    chmod(path.c_str(), 0755);
    return path;
}

static bool ParseBuildName(const std::string& name, std::string& version) {
    const std::string suffix = ".sh";
    if (name.size() <= suffix.size()) return false;
    if (name.compare(name.size() - suffix.size(), suffix.size(), suffix) != 0) return false;
    const std::string stem = name.substr(0, name.size() - suffix.size());
    if (stem.compare(0, 5, "MLBB-") == 0) {
        const size_t dash = stem.rfind('-');
        if (dash == std::string::npos || dash <= 5) return false;
        version = stem.substr(dash + 1);
        return SafeTag(version);
    }
    if (stem.compare(0, 5, "MLBB_") == 0) {
        version = stem.substr(5);
        return SafeTag(version);
    }
    return false;
}

static int TagRank(const std::string& tag) {
    int n = 0;
    if (sscanf(tag.c_str(), "S_%d", &n) == 1) return n;
    int a = 0, b = 0, c = 0;
    if (sscanf(tag.c_str(), "%d.%d.%d", &a, &b, &c) == 3) return a * 1000000 + b * 1000 + c;
    return -1;
}

void Updater::Sweep(const std::string& dir, const std::string& currentTag) {
    const int cur = TagRank(currentTag);
    if (cur < 0) return;
    DIR* d = opendir(dir.empty() ? "/data/local/tmp" : dir.c_str());
    if (!d) return;
    int prev = -1;
    bool havePrev = false;
    struct dirent* e;
    while ((e = readdir(d)) != nullptr) {
        std::string version;
        if (!ParseBuildName(e->d_name, version)) continue;
        const int rank = TagRank(version);
        if (rank < 0 || rank >= cur) continue;
        if (!havePrev || rank > prev) {
            prev = rank;
            havePrev = true;
        }
    }
    closedir(d);
    if (!havePrev) return;
    d = opendir(dir.empty() ? "/data/local/tmp" : dir.c_str());
    if (!d) return;
    char full[512];
    while ((e = readdir(d)) != nullptr) {
        std::string version;
        if (!ParseBuildName(e->d_name, version)) continue;
        const int rank = TagRank(version);
        if (rank >= 0 && rank < prev) {
            snprintf(full, sizeof(full), "%s/%s", dir.empty() ? "/data/local/tmp" : dir.c_str(), e->d_name);
            remove(full);
        }
    }
    closedir(d);
}
