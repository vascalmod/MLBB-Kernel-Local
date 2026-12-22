# Changelog

All notable changes to the application infrastructure in this session.

## 2026-12-22

### Drone View feature removal (complete)

- Removed the entire Drone View / camera-modification feature per user request:
  - Legacy Drone V1/V2 path in `main.cpp` (globals `EnableDrone`, `FieldView`,
    `EnableDroneV2`, `DroneHeight`, per-frame FOV/height writes, ESP-tab
    "DRONE CAMERA" UI, tab subtitle).
  - Guarded FOV "Camera Zoom" system: `FovGuardState`/`g_fovGuard`,
    `ResetFovWriteCache`, `FovGuardKill`, `FovGuardFailure`, `ReadFovValue`,
    `IsSaneCameraFov`, `ResolveLiveCamera`, `ConfirmProjectionDirtyPair`,
    `RestoreFieldOfView`, `ResetPointersWithFovRestore`,
    `WriteFovFloatIfChanged`, `setFieldOfView`, the FOV smoothing hook in the
    battle loop, and the `Features::FOV` namespace + Menu "Drone Camera" card.
  - Files deleted: `hack/FovProjectionPolicy.h`, `hack/FovSmoothing.h`,
    `tests/fov_projection_policy.cpp`, `tests/fov_smoothing.cpp`, the three
    drone docs under `docs/superpowers/`, and earlier `DroneHeightGuard.h`
    (already removed in the dead-code audit Wave 4).
  - Offsets removed: `Camera_m_fieldOfView` (0x154),
    `Camera_m_projectionDirtyFlags` (0x4E0), `Camera_m_projectionDirtyByte`
    (0x4E1). Preserved shared camera plumbing: `ptrs.CameraInternal`,
    `Camera_m_matrix`, `GetMainCamera()`, and the ESP view-matrix path.
  - Drone View specs/plans/changelog entries in this file were removed; see
    `docs/audit/DRONE_VIEW_REMOVAL_REPORT.md` for the full record.

## 2026-12-20

### Retribution: live server-table damage + CD anchor

- **Skill-chain readers (`hack/GameSDK.h`, `ShowSkillCompReader`)**
  - Added `skillBaseByGuid()`, `skillData()`, `skillElement()`, `skillId()`, `skillLevel()`, `skillNeedLevel()`, `retriDamage()`.
  - Chain: `m_Skills` dict (guid-keyed, live walk — not the stale blob copy) → `ShowSkillBase.m_skillData` → `ShowSkillData.config` SkillRef (inline at 0x10) → `SkillRef.m_orig` → `CData_Skill_Element`.
  - Every hop null-gated; broken link returns 0 / -1, never garbage.
- **Retri damage (`hack/hack.h` frame block)**
  - Damage now from the live table: `m_Value0` (base) + `m_Value1` (per-minute, fixed-point ×1000, computed in `int64_t`).
  - Falls back to the compile-time curve `GetRetriDamage()` when the chain read fails or yields `<= 0`.
- **Fail-closed CD anchor**
  - `g_retriLastCastBt` stamps the real touch; `ShouldTriggerRetriForMonster(..., baseCdMs)` blocks inside 90% of the table base CD (`m_SkillColdDown`, fail-closed, CDR-safe, requeue-safe).
  - `TriggerRetriTouch()` stamps only on fire; stale value after battle restart only loosens the gate.
- **Adaptive HP margin**
  - Spell ready: `HP - min(max(hp/50, 8), 60) <= dmg` (fire early); spell down: exact lethal.
- **Offsets (`hack/Offsets_Updated.h`)**
  - New "Retribution spell chain" section: `ShowSkillComp_m_Skills`, `ShowSkillBase_m_SkillData`, `ShowSkillBase_m_level`, `ShowSkillData_config`, `SkillRef_m_orig`, `CData_Skill_Element_m_SkillColdDown/m_NeedLevel/m_Value0–5` — all dump.cs line-referenced.

### ESP cooldown panel: live table base CDs

- **`Draw::DrawSkillCooldowns` (`hack/draw.h`)**
  - New signature: takes `remMs[]` + `baseMs[]`; ratio `1 - rem/base`; per-skill fallback to the old 20 s window when `baseMs == 0`.
- **`CoolDownData::remainingMs()` (`hack/GameSDK.h`)**
  - Raw uncapped remaining ms (previous capped seconds value kept for other consumers).
- **`ResolveEspCdBases()` + 64-row cache (`hack/hack.h`)**
  - One chain walk per (skillId, level) per battle; per-frame validation is a single 4-byte `m_level` read (rank-up re-walk).
  - `EspCdCacheReset()` hooked into the battle-time-reset block so stale rows never survive a requeue.

### Ult badge: hero-level gate fix

- **Root cause**: a sub-level-4 player with no cooldown-dict entry read `best = 0` = "ready" → the item-ESP ult badge drew with a green "active" dot on heroes that had not unlocked the ultimate.
- **`UltState` (`hack/hack.h`)**: extended with `ultUnlocked` / `ultNeedLevel`.
- **Unlock decision**: `heroLevel >= effNeed || best > 0`, where `effNeed` is the ult's table `m_NeedLevel` (fallback 4 = stock MLBB ult unlock; `best > 0` = CD running = proof of use, also covers a failed `m_Level` read). Sub-need level with no dict entry → locked.
- **Gate source**: the ult's need level is resolved by walking the player's own `m_Skills` for the first skill with `m_NeedLevel >= 2` (dict cooldown keys are composite `hid*100+30/40`, not skill ids, so the chain walk is the only source).
- **`consider()`**: `e.hasUlt = ui->second.ultUnlocked` — locked players get no badge; portrait + HP bar still render (HP refreshed from the spell state when present).
- Removed unused `ultFound` (set-but-never-read, strict-warnings violation).

### Memory-safety audit + overflow fix

- **Buffer overflow fixed (`hack/hack.h` retri frame block)**
  - The skills walk reused `SelfCoolDownBuffer[30]` with a `count <= 32` gate — up to 48 bytes of overflow when the dict held 31–32 skills. Gate tightened to `<= 30`.
- **Full bounds audit**: all 13 `ReadToBuffer` sites verified — every gate now matches its buffer capacity (`cb[30]`, `sb[32]`, `walkBuf 32×Entry`, `PlayerBuffer[10]`, `eb[16]`, `lbuf[16]`, `entries[16]`, `LogicFactBuf[128]`).
- **Write audit**: all new code is read-only against the target process (`read<T>` only, fail-closed to fallback values). The only `write<` in `hack.h` remains the pre-existing `setFieldOfView()` FOV feature, untouched.
- **State hygiene**: `g_ultStates` cleared on battle-time reversal; caches reset via `EspCdCacheReset()`.

### Verification

- NDK r26 clang, `aarch64-linux-android26`, syntax-only through `includes.h` with the `Android.mk` include set: zero errors.
- `-Wall -Wextra -Wunused-*` pass over the touched headers: no new warnings (remaining hits are pre-existing legacy: string-literal `char*`, `LOGE` format, float literal, unused `Loop`).


### Application audit

- **Settings persistence (`utils/Preferences.cpp`, `utils/Preferences.h`, `utils/ConfigManager.h`)**
  - `Save()` now propagates write failures instead of reporting false success.
  - Writes are atomic: serialize → `mkstemp` → `write` (EINTR-safe) → `close` → `rename`; the temp file is unlinked on failure.
  - `Flush(json& saved)` returns `bool` and fills the snapshot on success.
  - `IsDirty()` compares JSON directly via `DiffersFrom(const json&)` instead of serializing/reparsing.
  - Removed the unused `m_bInit` flag; added the missing `<mutex>` dependency.
  - Simplified the redundant `d_name` check in directory scanning.
- **UI (`renderer/Menu.h`)**
  - Fixed unmatched ImGui disabled scope around the Save button (`BeginDisabled(!s_dirty)` / `EndDisabled()` now unconditional).
- **GUI lifecycle (`NazgGUI/NazgGUI.h`, `NazgGUI/NazgGUI.cpp`)**
  - Added member initializers (`m_State`, EGL handles, `m_ImGUIContext`, `m_NativeWindow`).
  - `Initialize()` checks all EGL/Android window setup calls and returns failure on error.
  - Removed the extra `ANativeWindow_acquire`; cleared `m_ImGUIContext` after `DestroyContext`.
- **Startup/shutdown (`native-lib.cpp`)**
  - Startup failure paths clean up GUI/auth/security state and return `EXIT_FAILURE`.
  - Background worker thread is named and joined; `shouldThreadRun` is cleared before join.
- **Tests**
  - Added `tests/profile_save.cpp` covering failure and recovery paths for config saves.
  - Verified with `g++ -std=c++17 -Wall -Wextra -Werror` and a clean ARM64 NDK r26d build.

### Exit Both

- **Exit dialog (`renderer/Menu.h`)**
  - Confirmation copy updated in EN/ID/RU: "The menu and game will close."
- **Game close on confirmed exit (`native-lib.cpp`)**
  - Added `killGameIfRunning()` using `am force-stop com.mobile.legends` with a verified fallback to `SIGKILL`.
  - Replaced raw `SIGKILL` of `:UnityKillsMe` — on device that process is respawned by the game supervisor.
  - Kill runs only when `Menu::wantToExit` is set (the "Yes, Exit" button); security-triggered shutdown leaves the game alone.
- **Exit ordering and delay (`native-lib.cpp`)**
  - Menu teardown (`UnInitialize`, `Touch_Close`) completes first, then a 500 ms pause, then the game is closed.
- **Fixed teardown abort (`NazgGUI/NazgGUI.cpp`)**
  - Root cause: `AddFontFromMemoryTTF` was called with static embedded font arrays and default `FontDataOwnedByAtlas = true`, so ImGui freed static memory during `DestroyContext` and aborted ("Pointer tag … was truncated"). The abort occurred before the game-kill step.
  - Set `FontDataOwnedByAtlas = false` for both `Exo2_Regular_ttf` and `fa_solid_900_ttf`; ImGui now copies the data and frees only its own copy.
- **Device test (`tests/exit_both_adb.sh`)**
  - `--auto`: relaunches the game and replays the exact close sequence.
  - `--manual`: full flow verification after tapping "Yes, Exit".
  - Verified on device: menu exits, game processes close and do not respawn.
