#ifndef NAZG_PREFERENCE_H
#define NAZG_PREFERENCE_H

#include <fstream>
#include <mutex>
#include <stdexcept>
#include <string>

#include "json.hpp"

using json = nlohmann::json;
class Preferences {

    private:

    bool m_bStageOnly = false;
    json preferences;
    inline static std::string FILE_NAME = "/data/.config.json";

    std::mutex mLock;

    Preferences() {
        load();
    }

    // (Re)load content from FILE_NAME. Self-heals empty/corrupt files.
    // Never creates the file — save() owns creation, so mere reads (including
    // pre-main static-init) can't spawn phantom configs on alternate paths.
    void load() {
        std::lock_guard lock(this->mLock);
        std::ifstream file(this->FILE_NAME);
        if(file.is_open()) {
            try {
                if (file.peek() == std::ifstream::traits_type::eof()) throw std::runtime_error("empty prefs");
                file >> preferences;
            } catch (...) {
                preferences = json{};
            }
            file.close();
        } else {
            preferences = json{};
        }
    }

    bool save();

    public:

    // Point the store at an explicit file (a config profile) and load it.
    // Used by ConfigManager so the active profile IS the live store.
    static void SetFile(const std::string& path) {
        if (path.empty() || path == FILE_NAME) return;
        FILE_NAME = path;
        Get().load();
    }
    Preferences(const Preferences&) = delete;

    static Preferences& Get() {
        static Preferences s_Instance;
        return s_Instance;
    }

    // Staging mode: set() mutates memory only. Flush() writes to disk.
    // Used so menu edits never reach the profile file until Save.
    void SetStageOnly(bool v) {
        std::lock_guard lock(this->mLock);
        m_bStageOnly = v;
    }
    bool Flush(json& saved) {
        std::lock_guard lock(this->mLock);
        if (!save()) return false;
        saved = preferences;
        return true;
    }
    bool DiffersFrom(const json& saved) {
        std::lock_guard lock(this->mLock);
        return preferences != saved;
    }
    void Reload() { load(); }

    template<typename T>
    T get(const char* key) {
        std::lock_guard lock(this->mLock);
        if(preferences.contains(key))
            return static_cast<T>(preferences[key]);
        return T();
    }

    bool has(const char* key) {
        std::lock_guard lock(this->mLock);
        return preferences.contains(key);
    }

    template<typename T>
    void set(const char* key, const T& value) {
        std::lock_guard lock(this->mLock);
        preferences[key] = value;
        if (!m_bStageOnly) save();
    }

    template<typename T1, typename T2>
    std::pair<T1, T2> get2(const char *key) {
        std::lock_guard lock(this->mLock);
        T1 val1 = preferences.contains(key) ? static_cast<T1>(preferences[key]["val1"]) : T1();
        T2 val2 = preferences.contains(key) ? static_cast<T2>(preferences[key]["val2"]) : T2();
        return {val1, val2};
    }

    template<typename T1, typename T2>
    void set2(const char* key, const T1& val1, const T2 val2) {
        std::lock_guard lock(this->mLock);
        preferences[key]["val1"] = val1;
        preferences[key]["val2"] = val2;
        if (!m_bStageOnly) save();
    }

};

#endif //NAZG_PREFERENCES_H
