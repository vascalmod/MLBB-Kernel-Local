#pragma once
#include <string>

// Auto-update: version check -> verified download -> re-exec.
// Trust chain: TLS CA + exact SHA-256 match against the server row.
// A wrong hash deletes the payload and boots the old binary.
class Updater {
public:
    struct Info {
        bool update = false;
        std::string latest;
        std::string url;
        std::string sha256;
        std::string notes;
    };
    static Info Check(const std::string& tag);
    // Returns exec path on success, "" on any failure (caller boots old binary).
    // dir: folder holding the running binary (from argv[0]) — the update lands beside it.
    static std::string Fetch(const Info& info, const std::string& dir);
    // Delete older versioned binaries, keeping the running tag + newest older (rollback).
    static void Sweep(const std::string& dir, const std::string& currentTag);
};
