#ifndef NAZG_CONFIG_MANAGER_H
#define NAZG_CONFIG_MANAGER_H

#include <algorithm>
#include <cstdio>
#include <dirent.h>
#include <fstream>
#include <functional>
#include <string>
#include <vector>

#include "json.hpp"
#include "Preferences.h"

// ============================================================================
// ConfigManager — named profiles, no middleman.
//
// The ACTIVE profile file IS the live store: Preferences points at it
// directly, so menu toggles/sliders read and write the profile itself.
// There is no .config.json sidecar. Vascal_Config.json is the default.
//   * Save = snapshot the live file (marks the Saved state).
//   * Load = point Preferences at the profile (full replace, no merge).
//   * Dirty = live file differs from the snapshot at last load/save.
//   * The active name lives in <dir>/.active_config (never inside a profile).
// Fresh install: Vascal_Config.json is created with the default feature set.
// Upgrades: an orphan .config.json is adopted into Vascal_Config.json once,
// then deleted.
// ============================================================================
namespace ConfigManager {
    using json = nlohmann::json;
    using ApplyFn = std::function<void()>;

    inline std::string& Dir() { static std::string d; return d; }
    inline std::string& Active() { static std::string a; return a; }
    inline json& Snapshot() { static json s = json::object(); return s; }

    inline std::string ProfilePath(const std::string& name) { return Dir() + "/" + name; }
    inline std::string LiveFile() { return Active().empty() ? (Dir() + "/Vascal_Config.json") : ProfilePath(Active()); }
    inline std::string MarkerFile() { return Dir() + "/.active_config"; }

    inline bool FileExists(const std::string& p) {
        std::ifstream f(p);
        return f.is_open();
    }

    inline bool CopyFile(const std::string& src, const std::string& dst) {
        std::ifstream in(src, std::ios::binary);
        if (!in.is_open()) return false;
        std::ofstream out(dst, std::ios::binary | std::ios::trunc);
        if (!out.is_open()) return false;
        out << in.rdbuf();
        return in && out;
    }

    inline json ReadJsonFile(const std::string& p, bool& ok) {
        ok = false;
        std::ifstream f(p);
        if (!f.is_open()) return json::object();
        try {
            json j;
            f >> j;
            ok = true;
            return j;
        } catch (...) {
            return json::object();
        }
    }

    inline void WriteMarker(const std::string& name) {
        std::ofstream m(MarkerFile(), std::ios::trunc);
        if (m.is_open()) { m << name; m.close(); }
    }

    inline std::string ReadMarker() {
        std::ifstream m(MarkerFile());
        if (!m.is_open()) return "";
        std::string a;
        std::getline(m, a);
        while (!a.empty() && (a.back() == '\n' || a.back() == '\r' || a.back() == ' ')) a.pop_back();
        return a;
    }

    // The shipped default. The ONLY values ever enabled/configured by default.
    inline json DefaultConfig() {
        return json{
            {"Minimap Icon", true},
            {"Hide Border", true},
            {"Minimap Monsters", true},
            {"Minimap Minions Dot", true},
            {"Minimap_size", 385},
            {"Minimap_pos_x", 125},
            {"Minimap_icon_size", 25},
            {"Minimap_resp_x", 3},
            {"Minimap_resp_y", -20},
            {"MM_Rock_y", 7},
            {"MM_Cram_y", -4},
            {"MM_Crab_x", 10},
            {"MM Respawn Lord", true},
            {"MM Respawn Turtle", true},
            {"MM Respawn Lithowanderer", false},
            {"MM Respawn Fiend", true},
            {"MM Respawn Serpent", true},
            {"MM Respawn Crab", false},
            {"MM Respawn Rockursa", false},
            {"MM Respawn Lizard", false},
            {"MM Respawn Crammer", false},
            {"ESP Hero Name", true},
            {"ESP Health", true},
            {"ESP Box", true},
            {"ESP Cooldown", true},
            {"ESP Minions", true},
            {"ESP Turtle/Lord Alert", true},
            {"ESP Creep HP Text", true},
            {"ESP Creep Name", true},
            {"ESP Creep HP", true},
            {"ESP Diggie Alarm Bomb Alert", false},
            {"ESP Moskov Ultimate Map", false},
            {"ESP Moskov Ultimate Minimap", false},
            {"ESP Novaria Skill 2 Map", false},
            {"ESP Novaria Skill 2 Minimap", false},
            {"Lord", true},
            {"Turtle", true},
            {"Fiend(Red Buff)", true},
            {"Serpent(Blue Buff)", true},
            {"Kimmy Target Hero", true},
            {"Kimmy Target Minions+Monsters", true},
            {"Kimmy Target Tower", true},
            {"Kimmy Range", 6.0f},
            {"Kimmy Lead", 0.5f},
            {"Kimmy Smooth", 40.0f},
            {"Kimmy Drag Radius", 150.0f},
            {"Kimmy Heal Px", 3.0f},
            {"Kimmy Heal Frames", 3},
            {"ItemUI X", 135.0f},
            {"ItemUI Y", 410.0f},
            {"Intel Icon Size", 35.0f},
            {"Intel Offset X", 0.0f},
            {"Intel Offset Y", 0.0f},
            {"Language", 0},
        };
    }

    // Filename guard: bare name, safe charset, .json suffix, never the
    // live store or the marker. Returns "" when rejected.
    inline std::string Sanitize(const std::string& raw) {
        std::string b = raw;
        while (!b.empty() && (b.front() == ' ')) b.erase(b.begin());
        while (!b.empty() && (b.back() == ' ' || b.back() == '\n' || b.back() == '\r')) b.pop_back();
        const std::string suf = ".json";
        if (b.size() > suf.size() && b.compare(b.size() - suf.size(), suf.size(), suf) == 0)
            b.erase(b.size() - suf.size());
        if (b.empty() || b.size() > 48) return "";
        for (char c : b) {
            bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                      (c >= '0' && c <= '9') || c == '_' || c == '-';
            if (!ok) return "";
        }
        std::string out = b + ".json";
        if (out == ".config.json") return "";
        return out;
    }

    inline std::vector<std::string> List() {
        std::vector<std::string> names;
        DIR* dp = opendir(Dir().c_str());
        if (!dp) return names;
        while (dirent* e = readdir(dp)) {
            std::string n = e->d_name;
            if (n.empty() || n[0] == '.') continue;
            if (n.size() < 6 || n.compare(n.size() - 5, 5, ".json") != 0) continue;
            if (n == ".config.json") continue;
            names.push_back(n);
        }
        closedir(dp);
        std::sort(names.begin(), names.end());
        auto it = std::find(names.begin(), names.end(), "Vascal_Config.json");
        if (it != names.end()) std::rotate(names.begin(), it, it + 1);
        return names;
    }

    inline void TakeSnapshot() {
        bool ok = false;
        json j = ReadJsonFile(ProfilePath(Active()), ok);
        Snapshot() = ok ? j : json::object();
    }

    // Live state is the in-memory store (staging: disk untouched until Save).
    inline bool IsDirty() {
        return Preferences::Get().DiffersFrom(Snapshot());
    }

    // Write staged edits to the ACTIVE profile. Explicit user action only.
    inline bool Save() {
        if (Active().empty()) return false;
        return Preferences::Get().Flush(Snapshot());
    }

    // Point the live store at the named profile (full replace, no merge) and
    // apply it. No stale values survive: disabled in the profile stays disabled.
    inline bool Load(const std::string& name, const ApplyFn& apply) {
        if (name.empty() || !FileExists(ProfilePath(name))) return false;
        Preferences::Get().SetStageOnly(false);
        Preferences::SetFile(ProfilePath(name));
        Preferences::Get().Reload();
        Preferences::Get().SetStageOnly(true);
        if (apply) apply();
        Active() = name;
        WriteMarker(name);
        TakeSnapshot();
        return true;
    }

    // Rewrite the NAMED profile with factory defaults. Applies live only
    // when it is the active profile; otherwise the file just resets.
    inline bool ResetProfile(const std::string& name, const ApplyFn& apply) {
        if (name.empty() || !FileExists(ProfilePath(name))) return false;
        {
            std::ofstream f(ProfilePath(name), std::ios::trunc);
            if (!f.is_open()) return false;
            f << DefaultConfig().dump(4);
        }
        if (name == Active()) {
            Preferences::Get().SetStageOnly(false);
            Preferences::Get().Reload();
            Preferences::Get().SetStageOnly(true);
            if (apply) apply();
            TakeSnapshot();
        }
        return true;
    }

    // Next free Vascal_Config_NNN.json (001, 002, ...). Never overwrites.
    inline std::string NextAutoName() {
        for (int n = 1; n < 1000; n++) {
            char buf[32];
            snprintf(buf, sizeof(buf), "Vascal_Config_%03d.json", n);
            if (!FileExists(ProfilePath(buf))) return buf;
        }
        return "";
    }

    // Fresh profile: empty object => every toggle reads its OFF default,
    // numerics read neutral zeros. Becomes active immediately.
    inline bool Create(const std::string& rawName, const ApplyFn& apply) {
        std::string name = Sanitize(rawName);
        if (name.empty()) return false;
        if (FileExists(ProfilePath(name))) return false;
        {
            std::ofstream f(ProfilePath(name), std::ios::trunc);
            if (!f.is_open()) return false;
            f << "{}";
        }
        return Load(name, apply);
    }

    // Boot entry. Resolves the active profile and snapshots it. Files only —
    // the caller points Preferences at LiveFile() afterwards, then loads.
    //   * fresh install -> Vascal_Config.json created with defaults.
    //   * upgrade with orphan .config.json -> adopted into Vascal_Config.json
    //     once (legacy /data/.config.json too), then the sidecar is deleted.
    inline void Init(const std::string& dir, const ApplyFn& apply) {
        Dir() = dir;
        (void)apply;
        const std::string vascal = ProfilePath("Vascal_Config.json");
        if (!FileExists(vascal)) {
            bool adopted = CopyFile(Dir() + "/.config.json", vascal);
            if (!adopted) adopted = CopyFile("/data/.config.json", vascal);
            if (!adopted) {
                std::ofstream f(vascal, std::ios::trunc);
                if (f.is_open()) { f << DefaultConfig().dump(4); f.close(); }
            }
        }
        std::remove((Dir() + "/.config.json").c_str());
        std::string marked = ReadMarker();
        if (marked.empty() || !FileExists(ProfilePath(marked))) {
            marked = "Vascal_Config.json";
            WriteMarker(marked);
        }
        Active() = marked;
        TakeSnapshot();
    }
}

#endif
