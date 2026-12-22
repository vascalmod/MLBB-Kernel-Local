#pragma once
#include <cstdint>
#include <functional>

// Reads the live game UID without including hack headers.
// Reader signature: read u64/u32 at absolute address. Wired by AuthSession from the driver.
class GameIdentity {
public:
    using Read64 = std::function<uint64_t(uintptr_t)>;
    using Read32 = std::function<uint32_t(uintptr_t)>;

    GameIdentity(uintptr_t moduleBase, uint64_t classRva, uint64_t staticFieldsOff, uint64_t uidOff);

    // 0 = game absent / unreadable (caller treats as "wait").
    uint64_t ReadUid(const Read64& r64) const;

    static const char* BuildTag(); // "3.0.3" — must match server min_build comparisons

private:
    uintptr_t moduleBase_;
    uint64_t classRva_, staticOff_, uidOff_;
};
