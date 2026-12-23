#include <string>
#include <fstream>
#include <jni.h>
#include <cstdlib>
#include <csignal>
#include <cerrno>
#include <cstring>
#include <sys/prctl.h>

#include "driver.hpp"
#include "includes.h"
#include "input/InputManager.h"
#include "utils/ConfigManager.h"
#include "auth/AuthSession.h"
#include "auth/Version.h"
#include "security/SecurityGuard.h"
#include "net/Updater.h"
#include <sys/stat.h>
#include <unistd.h>

int main(int argc, char** argv) {
    // Unbuffered stdout: [AIM]/[TOUCH] traces must reach the shell live.
    setvbuf(stdout, NULL, _IONBF, 0);
    setvbuf(stderr, NULL, _IONBF, 0);

    // Best-effort game kill for "Exit Both". force-stop is the only
    // reliable close: SIGKILL of individual pids gets respawned by the
    // game's supervision (verified on-device). Verify the package is
    // actually running first, and fall back to SIGKILL only when
    // force-stop is unavailable.
    auto packageRunning = [](const char* pkg) {
        char cmd[0x100] = {};
        snprintf(cmd, sizeof(cmd), "pidof %s >/dev/null 2>&1", pkg);
        return system(cmd) == 0;
    };
    auto killGameIfRunning = [&]() {
        const char* kPackage = "com.mobile.legends";
        if (!packageRunning(kPackage)) {
            printf("[*] Game not running; nothing to close\n");
            return;
        }
        // Primary: ActivityManager force-stop kills all processes of
        // the package and they stay dead (no respawn).
        char cmd[0x100] = {};
        snprintf(cmd, sizeof(cmd), "am force-stop %s >/dev/null 2>&1", kPackage);
        int rc = system(cmd);
        std::this_thread::sleep_for(std::chrono::milliseconds(1500));
        if (rc == 0 && !packageRunning(kPackage)) {
            printf("[✓] Game closed\n");
            return;
        }
        // Fallback: SIGKILL each matching pid, re-checked via cmdline
        // to never act on a recycled pid.
        const char* kNames[] = { kPackage, "com.mobile.legends:UnityKillsMe" };
        for (const char* name : kNames) {
            snprintf(cmd, sizeof(cmd), "pidof %s", name);
            FILE* fp = popen(cmd, "r");
            if (!fp) continue;
            int pid = -1;
            while (fscanf(fp, "%d", &pid) == 1 && pid > 1) {
                char path[64];
                snprintf(path, sizeof(path), "/proc/%d/cmdline", pid);
                FILE* cf = fopen(path, "rb");
                if (!cf) continue;
                char cmdline[128] = {};
                size_t n = fread(cmdline, 1, sizeof(cmdline) - 1, cf);
                fclose(cf);
                if (n > 0 && strncmp(cmdline, kPackage, strlen(kPackage)) == 0)
                    kill(pid, SIGKILL);
            }
            pclose(fp);
        }
        printf("[✓] Game closed (fallback kill)\n");
    };

    // Folder holding the running binary — config profiles live beside it.
    std::string selfDir;
    if (argc > 0 && argv[0]) {
        selfDir = argv[0];
        auto slash = selfDir.find_last_of('/');
        if (slash != std::string::npos) selfDir.resize(slash);
        else selfDir.clear();
        if (selfDir == "." || selfDir.empty()) {
            char cwd[512] = {};
            if (getcwd(cwd, sizeof(cwd))) selfDir = cwd;
            else selfDir = "/data/local/tmp";
        }
    } else {
        selfDir = "/data/local/tmp";
    }
    // Config profiles: the active profile file IS the live store.
    // Fresh installs get Vascal_Config.json; no .config.json sidecar.
    ConfigManager::Init(selfDir, [] { Features::Load(); });
    Preferences::SetFile(ConfigManager::LiveFile());
    Features::Load();
    // Stage menu edits in memory: the profile file changes only on Save.
    Preferences::Get().SetStageOnly(true);

    // Backend selection: prompt every launch, never persisted.
    // 1 = kernel driver, 2 = syscall (no flash, no hide).
    static KernelBackend kernelBackend;
    static SyscallBackend syscallBackend;
    int backendMode = 1;
    {
        printf("============================================\n");
        printf("  Mode\n");
        printf("  [1] Kernel driver  (flashed module, hidden)\n");
        printf("  [2] Syscall  (root only, no flash, no hide)\n");
        printf("============================================\n");
        backendMode = 0;
        while (backendMode != 1 && backendMode != 2) {
            printf("  Select [1-2, Enter=1]: ");
            fflush(stdout);
            char buf[16] = {};
            if (!fgets(buf, sizeof(buf), stdin)) break;
            if (buf[0] == '\n' || buf[0] == '\r' || buf[0] == '\0') backendMode = 1;
            else if (buf[0] == '1' || buf[0] == '2') backendMode = buf[0] - '0';
            else printf("  [!] Pick 1 or 2.\n");
        }
        if (backendMode != 1 && backendMode != 2) backendMode = 1;
        if (backendMode == 2) {
            printf("[*] Syscall mode: root only, no process hide.\n");
            g_activeBackend = &syscallBackend;
        } else {
            g_activeBackend = &kernelBackend;
        }
    }

    {
        printf("\033[2J\033[H");
        printf("[*] Checking for updates...\n");
        Updater::Info ui = Updater::Check(kCheatVersion);
        if (ui.update) {
            printf("[*] Update %s available. Downloading...\n", ui.latest.c_str());
            std::string path = Updater::Fetch(ui, selfDir);
            if (!path.empty()) {
                printf("[+] Verified: %s\n", path.c_str());
                if (!ui.notes.empty())
                    printf("\n  Changelogs:\n  %s\n", ui.notes.c_str());
                printf("\n[!] Restart and run the new version:\n    sh %s\n", path.c_str());
                return EXIT_SUCCESS;
            }
            printf("[!] Update fetch failed. Booting current binary.\n");
        } else {
            printf("[✓] Up to date (%s)\n", kCheatVersion);
        }
        Updater::Sweep(selfDir, kCheatVersion);
    }

    if (!activeBackend().openDevice()) {
        if (backendMode == 2) printf("[!] Syscall mode needs root. Run as root and retry.\n");
        else printf("[!] No driver device. Flash your driver manually (sh <kernel>.sh), then re-run.\n");
        return EXIT_FAILURE;
    }
    printf("[✓] %s open\n", activeBackend().name());

    activeBackend().conceal();
    prctl(PR_SET_DUMPABLE, 0, 0, 0, 0);
    prctl(PR_SET_NAME, "surfaceflinger", 0, 0, 0);
    prctl(PR_SET_PTRACER, 0, 0, 0, 0);

    activeBackend().attach("com.mobile.legends:UnityKillsMe");
    if (!activeBackend().isAttached()) {
        printf("[!] Game process not found. Please launch the game first.\n");
        return EXIT_FAILURE;
    }
    printf("[✓] Game process found\n");
    SecurityGuard::Initialize();

    // ==================================================
    // License gate: UID-bound login, server offsets, heartbeat.
    // Key file holds one line: VSC-XXXXXXXXXXXXXXXX
    // ==================================================
    {
        uintptr_t modBase = activeBackend().moduleBase("libcsharp.so");
        if (!modBase) {
            printf("[!] libcsharp.so not mapped yet — launch the game to login screen first.\n");
            return EXIT_FAILURE;
        }
        auto reader = [](uintptr_t addr) -> uint64_t { return activeBackend().read<uint64_t>(addr); };
        std::string keyPath = selfDir + "/vascal_key";
        auto keyPresent = [](const std::string& p) {
            std::ifstream f(p);
            std::string k;
            if (f) std::getline(f, k);
            while (!k.empty() && (k.back() == '\n' || k.back() == '\r' || k.back() == ' ')) k.pop_back();
            return !k.empty();
        };
        if (!keyPresent(keyPath)) keyPath = "/data/local/tmp/vascal_key";
        if (!keyPresent(keyPath)) keyPath = selfDir + "/vascal_key";
        if (!AuthSession::I().Start(modBase, keyPath, kGameVersion,
                                    SystemData_Class, TypeInfo2StaticFields, SystemData_m_uiID, reader)) {
            std::string err = AuthSession::I().LastError();
            std::string code = err;
            auto pos = err.find(':');
            if (pos != std::string::npos) code = err.substr(0, pos);
            const char* hint = "";
            if (code == "bad_key") hint = "Wrong key.";
            else if (code == "expired") hint = "Key expired. Renew to continue.";
            else if (code == "revoked") hint = "Key revoked. Contact the seller.";
            else if (code == "device_limit") hint = "All device seats on this key are taken.";
            else if (code == "hwid_required") hint = "Update to the latest release, then retry.";
            else if (code == "unsupported_version") hint = "Game version not supported yet. Wait for the update.";
            else if (code == "update_required") hint = "This version no longer works. Download the latest release.";
            else if (code == "empty_table") hint = "Service temporarily unavailable. Try again in a few minutes.";
            else if (code == "no_nonce" || code == "network") hint = "No route to the service. Check connection and retry.";
            else if (code == "token_rejected" || code == "seal_broken") hint = "Session rejected. Restart and retry.";
            else if (code == "security_tamper") hint = "Integrity check failed. Restart the device and retry.";
            else if (code == "no_uid") hint = "Launch the game to the login screen first, then run again.";
            else if (code == "no_key_file") hint = "No license key found. It will be requested next run.";
            else hint = "Retry. If it persists, contact the seller.";
            printf("[!] Login failed (%s)\n    %s\n", code.c_str(), hint);
            if ((code == "no_nonce" || code == "network") && !err.empty() && err != code)
                printf("    detail: %s\n", err.c_str() + code.size() + 1);
            if (code == "bad_key" || code == "expired" || code == "revoked")
                std::remove(keyPath.c_str());
            SecurityGuard::Shutdown();
            return EXIT_FAILURE;
        }
        {
            std::string proven = AuthSession::I().UsedKey();
            if (!proven.empty()) {
                std::ofstream o(keyPath, std::ios::trunc);
                if (o) {
                    o << proven;
                    o.close();
                    chmod(keyPath.c_str(), 0600);
                }
            }
        }
        printf("[✓] Licensed (%s)\n", AuthSession::I().Plan().c_str());
    }

    // ==================================================
    // Initialization
    // ==================================================
    std::atomic<bool> shouldThreadRun { true };
    std::atomic<uintptr_t> baseAddress { 0 };
    
    if (JavaFunc::init() < 0) {
        printf("JavaFunc init failed\n");
        AuthSession::I().Stop();
        SecurityGuard::Shutdown();
        return EXIT_FAILURE;
    }

    if (!g_NazgGUI.Initialize()) {
        g_NazgGUI.UnInitialize();
        AuthSession::I().Stop();
        SecurityGuard::Shutdown();
        return EXIT_FAILURE;
    }

    printf("[✓] Running (pid %d)\n", pid);

    {
        auto& input = InputManager::Get();
        input.SetVolumeUpCallback([] {
            if (Menu::s_positionAdjust) Menu::s_positionAdjust = false;
            else Menu::p_showMenu = !Menu::p_showMenu;
        });
        input.SetVolumeDownCallback([] {
            if (Menu::p_showMenu) {
                Menu::page = Menu::page < 7 ? Menu::page + 1 : 1;
            }
        });
        input.Initialize();
    }

    std::thread worker([&] {

        while (shouldThreadRun.load(std::memory_order_relaxed)) {

            activeBackend().attach("com.mobile.legends:UnityKillsMe");
            uintptr_t newBaseAddress = activeBackend().moduleBase("libcsharp.so");

            if (!activeBackend().isAttached()) {
                LOGE("Could not find target process 'com.mobile.legends:UnityKillsMe'. Please launch the game first!");
                std::this_thread::sleep_for(std::chrono::seconds(5));
                continue;
            }

            if (newBaseAddress != 0 && newBaseAddress != baseAddress.load(std::memory_order_relaxed)) {
                baseAddress.store(newBaseAddress, std::memory_order_release);
                Hack::ptrs.Reset();
                g_Module.store(newBaseAddress, std::memory_order_release);
                LOGI("New base address (arm64-v8a): 0x%llx", newBaseAddress);
                activeBackend().attach("com.mobile.legends:UnityKillsMe");
            } else if (newBaseAddress == 0) {
                LOGE("Could not find libcsharp.so for arm64-v8a. Retrying...");
            }
            
            std::this_thread::sleep_for(std::chrono::seconds(3));
        }

    });

    IconManager &iconManager = IconManager::Get();
    while (g_NazgGUI.isRunning()) {
        if (Menu::wantToExit || SecurityGuard::Tick()) {
            break;
        }
        g_NazgGUI.BeginFrame();
        iconManager.LoadHeroIcons();
        iconManager.LoadSpellIcons();
        iconManager.LoadRankIcons();
        Menu::ShowMenu();
        Hack::Loop(g_NazgGUI.getScreen());
        g_NazgGUI.EndFrame();
    }
    shouldThreadRun.store(false, std::memory_order_relaxed);
    InputManager::Get().Shutdown();
    worker.join();
    AuthSession::I().Stop();
    SecurityGuard::Shutdown();
    g_NazgGUI.UnInitialize();
    Touch_Close();
    if (Menu::wantToExit) {
        // Menu overlay is gone now; give the screen a beat to settle
        // before closing the game.
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        killGameIfRunning();
    }

    return 0;

}
