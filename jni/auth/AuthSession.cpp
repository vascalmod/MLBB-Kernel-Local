#include "AuthSession.h"
#include "TokenVerifier.h"
#include "OffsetStore.h"
#include "Trust.h"
#include "DeviceId.h"
#include "../security/SecurityGuard.h"
#include "../net/ApiClient.h"
#include "../net/HttpsClient.h"
#include <fstream>
#include <iostream>
#include <random>
#include <chrono>
#include <ctime>
#include <cstdlib>
#include <sys/stat.h>

static int64_t Now() {
    return (int64_t)std::time(nullptr);
}

static std::string ReadKeyFile(const std::string& path) {
    std::ifstream f(path);
    std::string k;
    if (f) std::getline(f, k);
    while (!k.empty() && (k.back() == '\n' || k.back() == '\r' || k.back() == ' ')) k.pop_back();
    while (!k.empty() && k.front() == ' ') k.erase(k.begin());
    if (!k.empty()) return k;
    // No saved key — prompt only. Nothing touches disk until login succeeds.
    printf("License key: ");
    fflush(stdout);
    if (!std::getline(std::cin, k)) return "";
    while (!k.empty() && (k.back() == '\n' || k.back() == '\r' || k.back() == ' ')) k.pop_back();
    while (!k.empty() && k.front() == ' ') k.erase(k.begin());
    return k;
}

AuthSession& AuthSession::I() {
    static AuthSession s;
    return s;
}

bool AuthSession::Start(uintptr_t moduleBase, const std::string& keyPath, const std::string& gameVersion,
                        uint64_t classRva, uint64_t staticOff, uint64_t uidOff, Read64 reader) {
    if (SecurityGuard::IsTampered()) {
        lastError_ = "security_tamper";
        SecurityGuard::ClearSession();
        return false;
    }

    std::string key = ReadKeyFile(keyPath);
    if (key.empty()) {
        lastError_ = "no_key_file";
        SecurityGuard::ClearSession();
        return false;
    }
    moduleBase_ = moduleBase;
    keyPath_ = keyPath;
    usedKey_ = key;
    gameVersion_ = gameVersion;
    classRva_ = classRva;
    staticOff_ = staticOff;
    uidOff_ = uidOff;
    reader_ = reader;

    // Wait for the game to expose a UID (logged-in account). No UID, no session.
    GameIdentity ident(moduleBase_, classRva_, staticOff_, uidOff_);
    uint64_t uid = 0;
    for (int i = 0; i < 120; i++) {
        uid = ident.ReadUid(reader_);
        if (uid) break;
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    if (!uid) {
        lastError_ = "no_uid";
        SecurityGuard::ClearSession();
        return false;
    }
    uid_ = uid;

    LoginResult lr = ApiClient::Login(key, uid_, GameIdentity::BuildTag(), gameVersion_,
                                      DeviceId::Get(keyPath_.substr(0, keyPath_.find_last_of('/'))));
    if (!lr.ok) {
        std::string detail = HttpsClient::LastError();
        lastError_ = lr.error + (detail.empty() ? "" : ":" + detail);
        SecurityGuard::ClearSession();
        return false;
    }
    TokenClaims claims;
    if (!TokenVerifier::Verify(lr.token, uid_, &claims)) {
        lastError_ = "token_rejected";
        SecurityGuard::ClearSession();
        return false;
    }
    // Seal: rodata trust anchors must match the server-issued value for this build.
    if (!lr.sealTrust.empty() && Trust::Seal() != lr.sealTrust) {
        lastError_ = "seal_broken";
        SecurityGuard::ClearSession();
        return false;
    }
    {
        std::lock_guard<std::mutex> l(mu_);
        token_ = lr.token;
        tokenExp_ = claims.exp;
        plan_ = lr.plan;
        expiresAt_ = lr.expires_at;
        sealExpected_ = lr.sealTrust;
    }
    OffsetStore::I().Apply(lr.offsets);
    // Fail-closed: a thin/missing table means a wiped or bypassed backend — never arm.
    if (OffsetStore::I().Count() < 80) {
        lastError_ = "empty_table";
        SecurityGuard::ClearSession();
        return false;
    }
    SecurityGuard::MarkLoginSuccess();
    state_.store(AuthState::Valid);
    misses_ = 0;
    run_.store(true);
    beat_ = std::thread(&AuthSession::BeatLoop, this);
    return true;
}

void AuthSession::Stop() {
    run_.store(false);
    if (beat_.joinable()) beat_.join();
    SecurityGuard::ClearSession();
    state_.store(AuthState::LoggedOut);
}

void AuthSession::Kill(const char* why) {
    std::lock_guard<std::mutex> l(mu_);
    if (state_.load() == AuthState::Dead) return;
    lastError_ = why;
    SecurityGuard::ClearSession();
    // Randomized 30–90s enforcement delay: no immediate-exit oracle for crackers.
    std::random_device rd;
    killDelaySec_ = 30 + (int)(rd() % 61);
    deadAt_ = Now();
    state_.store(AuthState::Dead);
}

bool AuthSession::Enforced() const {
    if (state_.load() != AuthState::Dead) return false;
    return Now() - deadAt_ >= killDelaySec_;
}

void AuthSession::BeatLoop() {
    std::random_device rd;
    std::mt19937 gen(rd());
    while (run_.load()) {
        // Beat every ~8 min ± 2 (TTL is 12) — drift-free jitter.
        std::uniform_int_distribution<> jitter(360, 600);
        for (int s = 0; s < jitter(gen) && run_.load(); s++)
            std::this_thread::sleep_for(std::chrono::seconds(1));
        if (!run_.load()) break;

        GameIdentity ident(moduleBase_, classRva_, staticOff_, uidOff_);
        uint64_t live = ident.ReadUid(reader_);
        if (!live || live != uid_) {
            Kill(live ? "uid_changed" : "uid_lost");
            continue;
        }
        std::string tok;
        {
            std::lock_guard<std::mutex> l(mu_);
            tok = token_;
        }
        ApiClient::Beat b = ApiClient::Heartbeat(tok, uid_);
        if (b.ok) {
            misses_ = 0;
            // Random-tick seal recheck: ~1 beat in 8. Patched anchors die mid-session.
            {
                std::string expect;
                {
                    std::lock_guard<std::mutex> l(mu_);
                    expect = sealExpected_;
                }
                if (!expect.empty() && (rand() % 8) == 0 && Trust::Seal() != expect) {
                    Kill("seal_broken");
                    continue;
                }
            }
            if (!b.freshToken.empty()) {
                TokenClaims c;
                if (TokenVerifier::Verify(b.freshToken, uid_, &c)) {
                    std::lock_guard<std::mutex> l(mu_);
                    token_ = b.freshToken;
                    tokenExp_ = c.exp;
                } else {
                    Kill("token_rejected");
                    continue;
                }
            }
            if (state_.load() == AuthState::Degraded) state_.store(AuthState::Valid);
        } else if (b.error == "network") {
            if (++misses_ == 1) state_.store(AuthState::Degraded);
            else Kill("heartbeat_dark");
        } else {
            Kill(b.error.empty() ? "heartbeat" : b.error.c_str());
        }
    }
}

bool AuthSession::IsMenuAllowed() const {
    if (SecurityGuard::IsTampered() || !SecurityGuard::IsAuthenticated()) return false;
    AuthState s = state_.load();
    if (s == AuthState::Valid) return true;
    if (s == AuthState::Degraded) return true;
    return false; // Dead/LoggedOut — and Dead enforces after delay elsewhere
}

bool AuthSession::IsEspAllowed() const {
    if (SecurityGuard::IsTampered() || !SecurityGuard::IsAuthenticated()) return false;
    AuthState s = state_.load();
    if (s == AuthState::Valid) return true;
    if (s == AuthState::Degraded) {
        // Degraded grace: 20 min past last good beat (tracked via token exp window).
        return Now() < tokenExp_ + 1200;
    }
    return false;
}

bool AuthSession::IsRetriAllowed() const {
    return !SecurityGuard::IsTampered() && SecurityGuard::IsAuthenticated() &&
           state_.load() == AuthState::Valid && !Enforced();
}

std::string AuthSession::LastError() const {
    std::lock_guard<std::mutex> l(mu_);
    return lastError_;
}

std::string AuthSession::Plan() const {
    std::lock_guard<std::mutex> l(mu_);
    return plan_;
}

std::string AuthSession::ExpiresAt() const {
    std::lock_guard<std::mutex> l(mu_);
    return expiresAt_;
}

std::string AuthSession::UsedKey() const {
    return usedKey_;
}
