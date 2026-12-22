#pragma once
#include "StrGuard.h"
#include <string>

namespace PanelConfig {

static inline std::string GetConnectURL() {
    static constexpr auto _enc = StrGuard::encrypt("https://khalixct.x10.mx/connect");
    return StrGuard::decrypt(_enc);
}

static inline std::string GetGameID() {
    static constexpr auto _enc = StrGuard::encrypt("CODMGR");
    return StrGuard::decrypt(_enc);
}

static inline std::string GetAuthSalt() {
    static constexpr auto _enc = StrGuard::encrypt("Vm8Lk7Uj2JmsjCPVPVjrLa7zgfx3uz9E");
    return StrGuard::decrypt(_enc);
}

static inline std::string GetRequestFmt() {
    static constexpr auto _enc = StrGuard::encrypt("game=CODMGR&user_key=%s&serial=%s");
    return StrGuard::decrypt(_enc);
}

static inline std::string GetKeyFilePath() {
    static constexpr auto _enc = StrGuard::encrypt("/storage/emulated/0/Download/lxt.dat");
    return StrGuard::decrypt(_enc);
}

static inline std::string GetFavFilePath() {
    static constexpr auto _enc = StrGuard::encrypt("/storage/emulated/0/Download/NotaSkins.cpp");
    return StrGuard::decrypt(_enc);
}

static inline std::string GetConfigFilePath() {
    static constexpr auto _enc = StrGuard::encrypt("/storage/emulated/0/Download/tan_config.dat");
    return StrGuard::decrypt(_enc);
}

static inline std::string GetContentTypeHeader() {
    static constexpr auto _enc = StrGuard::encrypt("Content-Type: application/x-www-form-urlencoded");
    return StrGuard::decrypt(_enc);
}

static inline std::string GetScheme() {
    static constexpr auto _enc = StrGuard::encrypt("https");
    return StrGuard::decrypt(_enc);
}

static inline void GetPropKeyModel(char* buf, size_t len) {
    SG_ENCRYPT_BUF("ro.product.model", buf, len);
}

static inline void GetPropKeyRelease(char* buf, size_t len) {
    SG_ENCRYPT_BUF("ro.build.version.release", buf, len);
}

static inline void GetPropKeySerial(char* buf, size_t len) {
    SG_ENCRYPT_BUF("ro.serialno", buf, len);
}

static inline void GetPropKeyBootSerial(char* buf, size_t len) {
    SG_ENCRYPT_BUF("ro.boot.serialno", buf, len);
}

static inline std::string GetCurlLib() {
    static constexpr auto _enc = StrGuard::encrypt("libcurl.so");
    return StrGuard::decrypt(_enc);
}

static inline std::string GetCurlLibAlt() {
    static constexpr auto _enc = StrGuard::encrypt("libcurl_android.so");
    return StrGuard::decrypt(_enc);
}

static inline std::string GetAnogsLib() {
    static constexpr auto _enc = StrGuard::encrypt("libanogs.so");
    return StrGuard::decrypt(_enc);
}

static inline std::string GetUnityLib() {
    static constexpr auto _enc = StrGuard::encrypt("libunity.so");
    return StrGuard::decrypt(_enc);
}

}
