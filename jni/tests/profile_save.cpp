#include "ConfigManager.h"
#include <cassert>
#include <cstdlib>
#include <filesystem>
#include <iostream>

namespace fs = std::filesystem;
namespace cfg = ConfigManager;

int main() {
    char root[] = "/tmp/profile-save-XXXXXX";
    if (!mkdtemp(root)) return 2;
    cfg::Dir() = std::string(root) + "/profiles";
    cfg::Active() = "test.json";
    const fs::path path = cfg::LiveFile();
    Preferences::SetFile(path.string());
    auto& prefs = Preferences::Get();
    prefs.SetStageOnly(true);
    prefs.set("name", std::string("initial"));
    if (cfg::Save()) {
        fs::remove_all(root);
        std::cerr << "Save reported success with missing parent\n";
        return 1;
    }
    assert(cfg::IsDirty());
    fs::create_directory(cfg::Dir());
    assert(cfg::Save() && !cfg::IsDirty());
    const auto snapshot = cfg::Snapshot();
    auto bytes = [&] {
        std::ifstream input(path);
        return std::string(std::istreambuf_iterator<char>(input), {});
    };
    const auto original = bytes();
    assert(json::parse(original) == snapshot);
    prefs.set("name", std::string("\xff"));
    assert(!cfg::Save() && cfg::IsDirty());
    assert(bytes() == original && cfg::Snapshot() == snapshot);
    prefs.set("name", std::string("retry"));
    fs::rename(path, fs::path(root) / "original");
    fs::create_directory(path);
    assert(!cfg::Save() && cfg::IsDirty());
    assert(cfg::Snapshot() == snapshot);
    fs::remove(path);
    assert(fs::is_empty(cfg::Dir()));
    fs::rename(fs::path(root) / "original", path);
    assert(cfg::Save() && !cfg::IsDirty());
    prefs.Reload();
    assert(prefs.get<std::string>("name") == "retry");
    fs::remove_all(root);
}
