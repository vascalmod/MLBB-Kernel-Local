#pragma once
#include <array>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <string>
#include <sys/system_properties.h>

// Device binding: composite hardware id, hashed. Best-effort parts —
// every part present strengthens it; a persisted install UUID guarantees
// a stable value even on builds where system ids are unreachable.
namespace DeviceId {

inline std::string Prop(const char* name) {
    char v[PROP_VALUE_MAX] = {};
    if (__system_property_get(name, v) > 0) return std::string(v);
    return "";
}

inline std::string Shell(const char* cmd) {
    std::string out;
    FILE* p = popen(cmd, "r");
    if (!p) return out;
    char buf[128] = {};
    if (fgets(buf, sizeof(buf), p)) out = buf;
    pclose(p);
    while (!out.empty() && (out.back() == '\n' || out.back() == '\r' || out.back() == ' ')) out.pop_back();
    return out;
}

// fnv1a-64 of the composite, hex. No crypto dep needed for a binding tag.
inline std::string Get(const std::string& dir) {
    std::string parts;
    std::string aid = Shell("settings get secure android_id 2>/dev/null");
    if (!aid.empty() && aid != "null") parts += "a=" + aid + ";";
    std::string serial = Prop("ro.serialno");
    if (!serial.empty() && serial != "unknown") parts += "s=" + serial + ";";
    std::string model = Prop("ro.product.model");
    if (!model.empty()) parts += "m=" + model + ";";
    std::string fp = Prop("ro.build.fingerprint");
    if (!fp.empty()) parts += "f=" + fp + ";";

    // Stable install UUID fallback (and mixer): created once beside binary.
    std::string uuidPath = dir.empty() ? ".device_id" : dir + "/.device_id";
    std::string uuid;
    {
        FILE* f = fopen(uuidPath.c_str(), "r");
        if (f) {
            char buf[64] = {};
            if (fgets(buf, sizeof(buf), f)) uuid = buf;
            fclose(f);
            while (!uuid.empty() && (uuid.back() == '\n' || uuid.back() == '\r' || uuid.back() == ' ')) uuid.pop_back();
        }
    }
    if (uuid.empty()) {
        unsigned long long r1 = (unsigned long long)rand();
        unsigned long long r2 = (unsigned long long)rand() ^ (unsigned long long)time(nullptr);
        char buf[48];
        snprintf(buf, sizeof(buf), "%llx-%llx", r1, r2);
        uuid = buf;
        FILE* f = fopen(uuidPath.c_str(), "w");
        if (f) {
            fputs(uuid.c_str(), f);
            fclose(f);
        }
    }
    parts += "u=" + uuid;

    uint64_t h = 1469598103934665603ULL;
    for (unsigned char c : parts) {
        h ^= c;
        h *= 1099511628211ULL;
    }
    char hex[17];
    snprintf(hex, sizeof(hex), "%llx", (unsigned long long)h);
    return std::string(hex);
}

} // namespace DeviceId
