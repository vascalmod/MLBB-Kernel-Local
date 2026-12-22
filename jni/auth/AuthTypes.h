#pragma once
#include <cstdint>
#include <string>
#include <map>

// Shared auth vocabulary. No network, no crypto here.

enum class AuthState : uint8_t {
    LoggedOut = 0, // no session yet (or game UID not readable)
    Valid = 1,     // live token, heartbeat passing
    Degraded = 2,  // one missed beat — retrying, features still armed
    Dead = 3       // expired / revoked / tampered — features off
};

struct TokenClaims {
    std::string jti;
    uint64_t uid = 0;
    std::string key_id; // keys.kuuid, opaque to the client
    std::string build;
    std::string over; // offsets version (game_version row)
    int64_t exp = 0;  // unix seconds
};

// Server offset table: dotted path -> hex string, e.g. "classes.BattleManager" -> "0x635B290".
struct OffsetTable {
    std::map<std::string, std::string> values;
    std::string version; // game_version row id
};

struct LoginResult {
    bool ok = false;
    std::string error; // bad_key | expired | revoked | unsupported_version | device_limit | hwid_locked | ...
    std::string token;
    OffsetTable offsets;
    std::string plan;
    std::string expires_at;
    int expires_in = 0;
    std::string sealTrust; // expected Trust::Seal(), "" when server has none for this tag
};
