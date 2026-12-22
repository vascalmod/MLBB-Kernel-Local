# UNUSED_FILES — verified orphans (0 includers / 0 callers / not built)

## SAFE (deleted in Wave 1)

| # | Path | Size | Evidence |
|---|---|---|---|
| 1 | skill_mlbb/SkillIcons.h | 146.9 MB | 0 includers; UltIcon chain uses UltIcons.h; not in Android.mk |
| 2 | skill_mlbb/SkillIcons_loader.h | 205 B | 0 includers, not built |
| 3 | skill_mlbb/SkillIcons_loader.cpp | 2.4 KB | not in Android.mk |
| 4 | xdl/ (entire lib, wildcard-built) | 64 KB | 0 call sites for xdl_open/xdl_sym/xdl_close anywhere; only ref is dead include native-lib.cpp:12 (removed same wave) |
| 5 | Jenv/classes2.h | 229 KB | 0 includers; duplicate dex blob of classes.h (classes.h alive via JavaFunc.cpp:13) |
| 6 | ImGui/imspinner.h | 191 KB | 0 includers |
| 7 | renderer/fonts/Menu.h | 58 KB | 0 includers; duplicate of renderer/Menu.h (prior audit kept it pending confirmation — now confirmed) |
| 8 | NazgGUI/ANativeWindowCreator.h | 28 KB | 0 includers; replaced by JavaFunc::createNativeWindow |
| 9 | unity/MonoString.cpp + .h | 8.2 KB | MonoString.cpp IS in Android.mk but has 0 callers (GameSDK uses Utils.h utf16_to_utf8); removed from LOCAL_SRC_FILES same wave |
| 10 | ImGui/imgui_additional.h | 4.5 KB | 0 includers |
| 11 | auth/ServerOffsets.h | 538 B | 0 includers (Svr() zero callers) |
| 12 | utils/spinlock.h | 553 B | 0 includers |
| 13 | prompt.txt | 12 KB | task artifact, superseded by these reports |

Total: ~148 MB.

## LOW (Wave 2)

| # | Path | Action | Reason |
|---|---|---|---|
| L1 | ImGui/imgui_demo.cpp (411 KB) | excluded from wildcard in Android.mk | ShowDemoWindow never called |
| L2 | ImGui/imgui_stdlib.cpp (3 KB) | excluded from wildcard in Android.mk | std::string ImGui API unused |
| L3 | includes.h duplicate includes | removed | android/log.h ×2, unistd.h ×2 |
| L4 | native-lib.cpp:12 `#include "xdl/include/xdl.h"` | removed (Wave 1, required) | xdl deleted |
| L5 | parent run.sh:6 `MLBB-S43-1.0.0.sh` | fixed to 1.1.0 | build produces MLBB-S43-1.1.0.sh |
| L6 | jni/main.cpp (140 KB) | KEPT in place | foreign reference deliberately retained per prompt.txt |
| L7 | obj/ (384M), jni/obj/ (34M) | not touched | ndk-build artifacts; `ndk-build clean` when needed |

## MEDIUM (Wave 4 — EXECUTED 2026-12-22, user approved full removal)

| # | Item | Status |
|---|---|---|
| M1 | Kimmy/Ling dormant stack (kKimmyLingFeaturesEnabled): AimWorker.h, Aim:: namespace, auto_sword, Menu.h cards, hack.h engine (AimVelocity/AimConsider/AimEngage/AimHealCheck/AimDrawMarker/AimReset, AimBest/g_aimBest/g_aimSelf/g_aimHistory, AimTrack/AimForget, LingSkillDrag/UpdateAutoSwordLing/kLing_*/g_SwordState/g_dbgHeals, lingBtn/attackBtn) | REMOVED |
| M2 | hack/DroneHeightGuard.h + tests/drone_height_guard.cpp + hack.h include | REMOVED |
| M3 | OffsetStore::Get()/Version()/version_/ParseHex | REMOVED (Apply+Count kept — AuthSession.cpp:108-110) |
| — | Follow-on: 7 now-unused offsets in Offsets_Updated.h (BattleManager_m_RunBullets, Bullet_m_Id, Bullet_bulletPos, BattleBridge_uiKeySkill, UIKeySkill_dirPos, UIKeySkill_bPressSkill, BattleData_Class) | REMOVED |
| — | Kept intentionally: AimIsMonster() (used by alive MiniDotIgnored minimap filter) | KEPT |

## KEPT (verified alive — do not remove)

mem/ (entire Backend seam incl. NullBackend fallback), auth/ stack,
net/ stack, IconManager, draw.h, features.h vars, ConfigManager (minus
ResetToDefaults), Preferences, InputManager, Jenv/JavaFunc (minus dead
methods), NazgGUI (TouchHelper, DraggableCircle, clipboard, fonts),
utils/Utils.h, ELF/elf_util (ElfImg @ JavaFunc.cpp:231), hack/icon,
skill_mlbb PNG assets + UltIcon chain, security/SecurityGuard.cpp +
../ANTI_CRACK/Patrick/AntiChangePanel.h, include/ (curl/openssl),
tests/, full_dump/ (migration reference), docs/.
