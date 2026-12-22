#pragma once
#include <string>

// Trust anchors, AY-encrypted at rest. Decrypted copies live only in locals.
// Seal() = SHA256(host + pins + pubkey) — compared against the server-issued
// value at login and on random heartbeat ticks. Any rodata patch breaks it.
class Trust {
public:
    static std::string Host();
    static std::string Pins();
    static std::string PubKey();
    static std::string Seal(); // hex sha256 over the three above
};
