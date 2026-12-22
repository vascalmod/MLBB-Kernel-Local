#pragma once
#include <cstdint>
#include <string>
#include <map>
#include <mutex>
#include "AuthTypes.h"

// Runtime offset registry. Compiled Offsets.h values are the fallback;
// every successful login overwrites entries from the server table.
// Thread-safe: heartbeat thread writes, game threads read.
class OffsetStore {
public:
    static OffsetStore& I();

    void Apply(const OffsetTable& t); // parse "0x..." strings, swap in
    size_t Count() const; // live server keys — fail-closed gate reads this

private:
    OffsetStore() = default;
    mutable std::mutex mu_;
    std::map<std::string, uint64_t> table_;
};
