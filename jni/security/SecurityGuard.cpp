#include "SecurityGuard.h"

#include <ctime>

#include "../../ANTI_CRACK/Patrick/AntiChangePanel.h"

namespace SecurityGuard {

void Initialize() {
    static bool started = false;
    if (started) return;
    started = true;
    IntegrityGuard::ig_seal_shutdown(false);
    IntegrityGuard::ig_commit_auth(false);
    IntegrityGuard::ig_commit_valid(false);
    IntegrityGuard::ig_commit_session(false);
    IntegrityGuard::ig_start_periodic();
}

void MarkLoginSuccess() {
    IntegrityGuard::ig_complete_login();
}

void ClearSession() {
    IntegrityGuard::ig_commit_auth(false);
    IntegrityGuard::ig_commit_valid(false);
    IntegrityGuard::ig_commit_session(false);
}

bool IsTampered() {
    return IntegrityGuard::ig_tamper_detected();
}

bool IsAuthenticated() {
    return IntegrityGuard::ig_is_authenticated();
}

bool Tick() {
    static int tamperFrames = 0;
    static int cleanFrames = 0;
    const bool tamperNow = IsTampered() || !IsAuthenticated();
    if (tamperNow) {
        ++tamperFrames;
        cleanFrames = 0;
    } else {
        ++cleanFrames;
        if (cleanFrames >= 600 && tamperFrames > 0) {
            --tamperFrames;
            cleanFrames = 0;
        }
    }
    if (tamperFrames >= 3600) {
        Shutdown();
        return true;
    }
    return false;
}

void Shutdown() {
    IntegrityGuard::ig_seal_shutdown(true);
}

} // namespace SecurityGuard
