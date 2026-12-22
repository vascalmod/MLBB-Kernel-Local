# PROJECT_INVENTORY — MLBB_Kernel_Local/jni

Audit date: 2026-12-22. Method: grep/read cross-check of every include,
Android.mk sources, and call sites. Baseline build verified before audit:
`./build.sh` exit 0, artifact `libs/arm64-v8a/MLBB-S43-1.1.0.sh`.

## Build ground truth (Android.mk)

- Explicit sources: native-lib.cpp, hack/icon/IconManager.cpp,
  unity/MonoString.cpp, Jenv/JavaFunc.cpp, ELF/elf_util.cpp,
  utils/Preferences.cpp, auth/{GameIdentity,TokenVerifier,OffsetStore,
  AuthSession,Trust}.cpp, security/SecurityGuard.cpp,
  net/{HttpsClient,ApiClient,Updater}.cpp
- Wildcards: `mem/*.cpp`, `ImGui/*.cpp`, `NazgGUI/*.cpp`, `input/*.cpp`,
  `xdl/*.c`
- Prebuilt static: libs/arm64-v8a/{libcrypto,libssl,libcurl}.a
- Module name from Version.h: `MLBB-<tag>-<ver>.sh` → MLBB-S43-1.1.0.sh
- NOT built: main.cpp (foreign reference kept per prompt.txt)

## Directory-by-directory

| Dir | Contents | Status |
|---|---|---|
| jni/ root | native-lib.cpp (entry, built), main.cpp (NOT built, foreign ref), includes.h, prompt.txt | prompt.txt = task artifact |
| hack/ | hack.h (core), features.h (kill switch kKimmyLingFeaturesEnabled=false), Offsets_Updated.h, RoomInfo.h, GameSDK.h, draw.h, FovProjectionPolicy/FovSmoothing, AimWorker.h, DroneHeightGuard.h, driver/driver.hpp | all built/used except noted dead code |
| hack/icon/ | IconManager.cpp/.h + PNG data lists | ALIVE (all methods called) |
| skill_mlbb/ | PNG assets + UltIcon.h→UltIcons.h chain (ALIVE); SkillIcons.h 147MB orphan; SkillIcons_loader.* orphan | mixed |
| ImGui/ | full Dear ImGui + imgui_demo.cpp (dead weight) + imgui_stdlib.cpp (unused) + orphans imgui_additional.h, imspinner.h | wildcard-built |
| renderer/ | Menu.h (alive), fonts/Menu.h (orphan dup) | mixed |
| unity/ | MonoString.cpp/.h built but 0 callers; headers with TMatrix/iTransform* dead | mixed |
| Jenv/ | JavaFunc.cpp/.h (alive; 8 dead methods), classes.h (alive), classes2.h (orphan dup 229KB) | mixed |
| ELF/ | elf_util.cpp/.h — ElfImg used at JavaFunc.cpp:231 | ALIVE |
| utils/ | Preferences.cpp/.h alive (incl get2/set2/Reload/Flush/DiffersFrom), Utils.h alive, spinlock.h orphan | mixed |
| auth/ | GameIdentity, TokenVerifier, OffsetStore (Apply+Count alive; Get/Version unused), AuthSession, Trust — all built | ALIVE |
| security/ | SecurityGuard.cpp — includes ../ANTI_CRACK/Patrick/AntiChangePanel.h (cross-dir dep, exists) | ALIVE |
| net/ | ApiClient, HttpsClient, Updater, CaBundle | ALIVE |
| mem/ | Backend seam, KernelBackend, SyscallBackend, NullBackend (fallback) | ALIVE |
| NazgGUI/ | TouchHelper, DraggableCircle, clipboard/java_clipboard, fonts/* alive; ANativeWindowCreator.h orphan | mixed |
| input/ | InputManager | ALIVE |
| xdl/ | whole library wildcard-built but 0 call sites | DEAD |
| include/ | curl/openssl headers for prebuilt .a | ALIVE |
| tests/ | host test harnesses (standalone g++), exit_both_adb.sh | ALIVE (manual) |
| full_dump/ | 78M addresses, 73M dump.cs, 52M il2cpp.h, 311M metadata — migration reference | KEEP |
| docs/ | plans, prior audit results | KEEP |

## Parent project (context, not audited for removal)

- build.sh (ndk-build wrapper, --clean/--push), run.sh (STALE: runs
  MLBB-S43-1.0.0.sh, build produces 1.1.0)
- driver/ (24 kernel module .sh scripts), server/ (Vercel auth backend)
- libs/arm64-v8a/MLBB-S43-1.1.0.sh (built artifact)
- obj/ (384M) + jni/obj/ (34M) build artifacts — ndk-build clean, not manual
- ANTI_CRACK/Patrick/AntiChangePanel.h — required by security/SecurityGuard.cpp
- Sibling copies (MLBB_Kernel, *(Copy)*, backup_jni, BACKUP, EXTERNAL-MLBB) — out of scope

## Naming note

Two `ptrs` globals exist and are both used: `Hack::ptrs` (Pointers_t,
hack.h:109) and global `Ptrs_t ptrs` (RoomInfo.h:421). Confusing names, not
duplicates.
