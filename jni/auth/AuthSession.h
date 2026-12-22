#pragma once
#include <string>
#include <thread>
#include <atomic>
#include <mutex>
#include <functional>
#include "AuthTypes.h"
#include "GameIdentity.h"

// Owns login -> heartbeat lifecycle. No single boolean gates the product:
// menu, ESP, and retri each query their own accessor (split verdict),
// and death enforces after a randomized delay (no immediate-exit oracle).
class AuthSession {
public:
    static AuthSession& I();

    using Read64 = GameIdentity::Read64;

    // keyPath: file holding the license key (trimmed). gameVersion: e.g. "2.2.16.12322".
    // classRva/staticOff/uidOff bootstrap GameIdentity until the server table arrives.
    bool Start(uintptr_t moduleBase, const std::string& keyPath, const std::string& gameVersion,
               uint64_t classRva, uint64_t staticOff, uint64_t uidOff, Read64 reader);
    void Stop();

    AuthState State() const { return state_.load(); }
    bool IsMenuAllowed() const; // Valid || Degraded
    bool IsEspAllowed() const;  // Valid || (Degraded && beat age < 20min)
    bool IsRetriAllowed() const; // Valid only — strictest gate
    std::string LastError() const;
    std::string Plan() const;
    std::string ExpiresAt() const;
    std::string UsedKey() const; // key that earned the session — caller persists on success only

private:
    AuthSession() = default;
    void BeatLoop();
    void Kill(const char* why); // -> Dead with randomized enforcement delay
    bool Enforced() const;      // delay elapsed?

    mutable std::mutex mu_;
    std::thread beat_;
    std::atomic<bool> run_{false};
    std::atomic<AuthState> state_{AuthState::LoggedOut};
    std::string token_, lastError_, keyPath_, gameVersion_, plan_, expiresAt_, usedKey_, sealExpected_;
    uintptr_t moduleBase_ = 0;
    uint64_t classRva_ = 0, staticOff_ = 0, uidOff_ = 0;
    Read64 reader_;
    uint64_t uid_ = 0;
    int64_t tokenExp_ = 0;
    int misses_ = 0;
    int64_t deadAt_ = 0;
    int killDelaySec_ = 0;
};
