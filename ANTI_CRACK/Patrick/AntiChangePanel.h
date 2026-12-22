#pragma once
#include <stdint.h>
#include <atomic>
#include <pthread.h>
#include <string.h>
#include <dlfcn.h>
#include <netdb.h>
#include <unistd.h>
#include <sys/system_properties.h>
#include <android/log.h>

#define IG_TAG "NB_IG"

namespace IntegrityGuard {

static std::atomic<uint32_t> g_authCanary      {0};
static std::atomic<uint64_t> g_validState      {0};
static std::atomic<uint32_t> g_shutdownCanary  {0};
static std::atomic<bool>     g_tamperDetected  {false};
static std::atomic<uint32_t> g_sessionGuard    {0};
static std::atomic<uint64_t> g_loginTimestamp  {0};
static std::atomic<uint32_t> g_initGuard       {0};
static std::atomic<uint32_t> g_sessionEpoch    {0};
static pthread_mutex_t       g_igMutex          = PTHREAD_MUTEX_INITIALIZER;

static constexpr uint32_t kAuthSeed    = 0xA3F1C2D7u;
static constexpr uint32_t kValidSeed   = 0x7E4B9A5Cu;
static constexpr uint32_t kShutSeed    = 0xD2E61F83u;
static constexpr uint32_t kSessionSeed = 0xF1B4E8C2u;
static constexpr uint32_t kInitSeed    = 0x3C9A7F21u;

static inline uint32_t ig_mix(uint32_t v) {
    v ^= v >> 16;
    v *= 0x45d9f3bu;
    v ^= v >> 16;
    return v;
}

static inline uint32_t ig_mix2(uint32_t v, uint32_t salt) {
    v ^= salt;
    v ^= v >> 13;
    v *= 0x9e3779b9u;
    v ^= v >> 17;
    return v;
}

static inline void ig_commit_auth(bool authenticated) {
    uint32_t token = authenticated ? ig_mix(kAuthSeed) : 0u;
    g_authCanary.store(token, std::memory_order_release);
}

static inline void ig_commit_valid(bool valid) {
    const uint32_t token = valid ? ig_mix(kValidSeed) : 0u;
    const uint64_t state = (static_cast<uint64_t>(token) << 32) | static_cast<uint64_t>(~token);
    g_validState.store(state, std::memory_order_release);
}

static inline void ig_commit_session(bool active) {
    uint32_t epoch = g_sessionEpoch.load(std::memory_order_acquire);
    uint32_t token = active ? ig_mix2(kSessionSeed, epoch) : 0u;
    g_sessionGuard.store(token, std::memory_order_release);
}

static inline void ig_mark_initialized() {
    g_initGuard.store(ig_mix(kInitSeed), std::memory_order_release);
}

static inline bool ig_check_initialized() {
    return g_initGuard.load(std::memory_order_acquire) == ig_mix(kInitSeed);
}

static inline bool ig_check_auth() {
    return g_authCanary.load(std::memory_order_acquire) == ig_mix(kAuthSeed);
}

static inline bool ig_check_valid() {
    const uint64_t state = g_validState.load(std::memory_order_acquire);
    const uint32_t token = static_cast<uint32_t>(state >> 32);
    const uint32_t mirror = static_cast<uint32_t>(state & 0xFFFFFFFFu);
    if (mirror != ~token) {
        g_tamperDetected.store(true, std::memory_order_release);
        return false;
    }
    return token == ig_mix(kValidSeed);
}

static inline bool ig_check_session() {
    uint32_t epoch = g_sessionEpoch.load(std::memory_order_acquire);
    return g_sessionGuard.load(std::memory_order_acquire) == ig_mix2(kSessionSeed, epoch);
}

static inline bool ig_check_all() {
    return ig_check_auth() && ig_check_valid() && ig_check_session() && ig_check_initialized();
}

static inline uint32_t ig_get_guard_count() {
    uint32_t count = 0;
    if (ig_check_auth())        ++count;
    if (ig_check_valid())       ++count;
    if (ig_check_session())     ++count;
    if (ig_check_initialized()) ++count;
    return count;
}

static inline void ig_seal_shutdown(bool shuttingDown) {
    uint32_t token = shuttingDown ? ig_mix(kShutSeed) : 0u;
    g_shutdownCanary.store(token, std::memory_order_release);
}

static inline bool ig_is_shutting_down() {
    return g_shutdownCanary.load(std::memory_order_acquire) == ig_mix(kShutSeed);
}

static inline bool ig_tamper_detected() {
    return g_tamperDetected.load(std::memory_order_acquire);
}

static inline void ig_signal_tamper(const char* site) {
    (void)site;
    g_tamperDetected.store(true, std::memory_order_release);
}

static inline void ig_complete_login() {
    uint32_t newEpoch = g_sessionEpoch.load(std::memory_order_acquire) + 1u;
    g_sessionEpoch.store(newEpoch, std::memory_order_release);
    g_loginTimestamp.store((uint64_t)time(nullptr), std::memory_order_release);
    ig_commit_auth(true);
    ig_commit_valid(true);
    ig_commit_session(true);
    ig_mark_initialized();
    g_tamperDetected.store(false, std::memory_order_release);
}

static inline bool ig_is_authenticated() {
    if (!ig_check_initialized()) return false;
    uint32_t guards = ig_get_guard_count();
    return guards >= 3;
}

static bool ig_scan_redirect_libraries() {
    FILE* fp = fopen("/proc/self/maps", "r");
    if (!fp) return false;

    char line[512];
    bool suspiciousFound = false;
    while (fgets(line, sizeof(line), fp)) {
        if (strstr(line, "libmultinetwork") || strstr(line, "libvpn")) continue;
        if (strstr(line, "memfd:") || strstr(line, "/memfd:")) continue;

        char path[256] = {0};
        uintptr_t start = 0, end = 0;
        char perms[5] = {0};
        if (sscanf(line, "%lx-%lx %4s %*s %*s %*s %255s", &start, &end, perms, path) < 4) continue;
        if (perms[0] != 'r' || perms[2] != 'x') continue;
        if (!strstr(path, ".so")) continue;
        if (strstr(path, "libdobby") || strstr(path, "libinteguard")) continue;

        void* h = dlopen(path, RTLD_NOW | RTLD_NOLOAD);
        if (!h) continue;

        void* symbols[] = {
            dlsym(h, "SSL_set_tlsext_host_name"),
            dlsym(h, "SSL_write"),
            dlsym(h, "SSL_CTX_set_verify"),
            dlsym(h, "curl_easy_setopt")
        };

        for (void* sym : symbols) {
            if (!sym) continue;

            Dl_info info{};
            if (dladdr(sym, &info) == 0 || !info.dli_fname) continue;

            const char* owner = strrchr(info.dli_fname, '/');
            owner = owner ? owner + 1 : info.dli_fname;

            const char* scannedName = strrchr(path, '/');
            scannedName = scannedName ? scannedName + 1 : path;

            const bool legitimateOwner =
                (strcmp(owner, scannedName) == 0) ||
                strstr(owner, "libssl")             || strstr(owner, "libcurl")          ||
                strstr(owner, "libopenssl")         || strstr(owner, "libboringssl")     ||
                strstr(owner, "libcrypto")          || strstr(owner, "libmbedtls")       ||
                strstr(owner, "libconscrypt")       || strstr(owner, "libnativehelper")  ||
                strstr(owner, "libnetd_client")     || strstr(owner, "libandroid_net")   ||
                strstr(owner, "libchromium_net")    || strstr(owner, "libjavacrypto")    ||
                strstr(owner, "libjsse")            || strstr(owner, "libokhttp")        ||
                strstr(owner, "libcurl_android")    || strstr(owner, "libssl_curl")      ||
                strstr(owner, "libwebviewchromium") || strstr(owner, "libnetwork_tls")   ||
                strstr(owner, "libc.so")            || strstr(owner, "libc+")            ||
                strstr(owner, "libdl.so")           || strstr(owner, "libdvm")           ||
                strstr(owner, "libdobby")           || strstr(owner, "libinteguard")     ||
                strstr(owner, "libnullbyte")        || strstr(owner, "libil2cpp")        ||
                strstr(owner, "libunity")           || strstr(owner, "libandroid")       ||
                strstr(owner, "libGLES")            || strstr(owner, "libEGL")           ||
                strstr(owner, "libvulkan")          || strstr(owner, "libskia")          ||
                strstr(owner, "libgnustl")          || strstr(owner, "libc++")           ||
                strstr(owner, "libstdc++")          || strstr(owner, "libm.so")          ||
                strstr(owner, "libz.so")            || strstr(owner, "liblog.so");

            if (!legitimateOwner) {
                suspiciousFound = true;
                break;
            }
        }

        dlclose(h);
        if (suspiciousFound) break;
    }

    fclose(fp);
    return suspiciousFound;
}

static bool ig_check_getaddrinfo_hook() {
    void* libc = dlopen("libc.so", RTLD_NOW | RTLD_NOLOAD);
    if (!libc) return false;

    typedef int (*t_gai)(const char*, const char*, const struct addrinfo*, struct addrinfo**);
    t_gai sym = (t_gai)dlsym(libc, "getaddrinfo");
    dlclose(libc);
    if (!sym) return false;

    Dl_info info{};
    if (dladdr(reinterpret_cast<void*>(sym), &info) == 0 || !info.dli_fname) return false;

    const char* owner = strrchr(info.dli_fname, '/');
    owner = owner ? owner + 1 : info.dli_fname;

    const bool ownerIsExpected =
        strstr(owner, "libc.so")       != nullptr ||
        strstr(owner, "libc+")         != nullptr ||
        strstr(owner, "libdl.so")      != nullptr ||
        strstr(owner, "libdobby")      != nullptr ||
        strstr(owner, "libinteguard")  != nullptr ||
        strstr(owner, "libHype.so")    != nullptr ||
        strstr(owner, "libil2cpp")     != nullptr ||
        strstr(owner, "libunity")      != nullptr ||
        strstr(owner, "libanogs")      != nullptr;

    return !ownerIsExpected;
}

static void* ig_periodic_check(void* arg) {
    (void)arg;
    usleep(90000000);

    int consecutiveLibFailures   = 0;
    int consecutiveDnsFailures   = 0;

    for (int i = 0; i < 120; ++i) {
        usleep(20000000);
        if (ig_is_shutting_down()) break;

        if (!ig_check_auth()) continue;

        if (!ig_check_initialized()) continue;

        const bool librarySuspicious  = ig_scan_redirect_libraries();
        const bool resolverSuspicious = (i % 30 == 0) && ig_check_getaddrinfo_hook();

        if (librarySuspicious) {
            ++consecutiveLibFailures;
        } else {
            if (consecutiveLibFailures > 0) --consecutiveLibFailures;
        }

        if (resolverSuspicious) {
            ++consecutiveDnsFailures;
        } else {
            if (consecutiveDnsFailures > 0) --consecutiveDnsFailures;
        }

        if (consecutiveLibFailures >= 8) {
            ig_signal_tamper("ssl_hook_scan");
            break;
        }

        if (consecutiveDnsFailures >= 4) {
            ig_signal_tamper("getaddrinfo_hook");
            break;
        }
    }
    return nullptr;
}

static inline void ig_start_periodic() {
    pthread_t tid;
    pthread_create(&tid, nullptr, ig_periodic_check, nullptr);
    pthread_detach(tid);
}

}
