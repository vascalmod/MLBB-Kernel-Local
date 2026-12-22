#include "GameIdentity.h"
#include "Version.h"

GameIdentity::GameIdentity(uintptr_t moduleBase, uint64_t classRva, uint64_t staticFieldsOff, uint64_t uidOff)
    : moduleBase_(moduleBase), classRva_(classRva), staticOff_(staticFieldsOff), uidOff_(uidOff) {}

uint64_t GameIdentity::ReadUid(const Read64& r64) const {
    if (!moduleBase_ || !r64) return 0;
    uint64_t klass = 0, statics = 0, uid = 0;
    klass = r64(moduleBase_ + classRva_);
    if (!klass) return 0;
    statics = r64(klass + staticOff_);
    if (!statics) return 0;
    uid = r64(statics + uidOff_);
    return uid; // 0 when logged out — caller waits
}

const char* GameIdentity::BuildTag() {
    return kCheatVersion;
}
