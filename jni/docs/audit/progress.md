# SDD ledger — plan: inline audit cleanup (no plan file; approved conversation summary)

Ruling: executing-plans adapted to non-git tree — no worktree/commits possible;
verification = full ndk-build per wave; rollback = tar backup in this directory.
Ruling: baseline = incremental build (exit 0); post-change verification also
incremental; a --clean rebuild at the end if any doubt remains.

Pre-flight: Wave 1 deletes are leaf files (0 includers) + 2 companion edits
(native-lib include, Android.mk MonoString/xdl) — no inter-wave conflicts;
Wave 2/3 touch disjoint files. No shared interfaces between waves.

Task 1: Baseline build — complete. ./build.sh exit 0, MLBB-S43-1.1.0.sh
installed, MD5 e00de74a0c023eb9502316ece28f3484 (baseline_build.log).
Task 2: 5 audit reports written to jni/docs/audit/ — complete.

Ruling: Wave 1 needed a third companion edit not in the plan — includes.h:47
`#include "MonoString.h"` (audit had tracked MonoString via Android.mk only;
includes.h was missed). Removed; cost if wrong: none, MonoString.h is gone
from the tree entirely.

Task 3 (Wave 1): complete. Deleted 13 paths (SkillIcons.h, SkillIcons_loader.*
xdl/, classes2.h, imspinner.h, renderer/fonts/Menu.h, ANativeWindowCreator.h
MonoString.*, imgui_additional.h, ServerOffsets.h, spinlock.h, prompt.txt).
Edits: native-lib.cpp xdl include removed; Android.mk MonoString source +
xdl wildcard + xdl include dirs removed; includes.h MonoString include
removed (ruling above). Backup: backup_pre_cleanup_2026-12-22.tar.gz (28
entries). Verify: ./build.sh exit 0, Install line present; llvm-nm binary →
0 xdl symbols; project grep → no references to deleted basenames (only 2
comment mentions of ANativeWindowCreator in NazgGUI.cpp).

Task 4 (Wave 2): complete. Android.mk: imgui_demo.cpp + imgui_stdlib.cpp
excluded from ImGui wildcard via filter-out. includes.h: duplicate
android/log.h + unistd.h includes removed. Parent run.sh:6: 1.0.0 → 1.1.0.
Verify: ./build.sh exit 0, Install line present (wave2_build.log).

Wave 3 rulings so far:
Ruling: audit wrong on GetAchievementTitle — real caller renderer/Menu.h:1078;
KEPT. Removed only GetMostPlayedRoad + GetHeroRoad from RoomInfo.h.
Ruling: audit wrong on RoomData_t::sNamePtr — alive via sName() callers
(RoomInfo.h:642/655/658, Menu.h:1049); KEPT. Removed retriDamage +
skillBaseByGuid from GameSDK.h (only caller of each was the other; hack.h
walks inline, skillNeedLevel/skillData/skillElement kept).
Ruling: LOGD kept — active call site hack.h:1077 (audit wrong). LOGW
removed from global.h AND NazgGUI.h (0 callers in either).
Ruling: FovGuardState dead fields trimmed to lastScaleLo + scaleLoValid only
(hack.h:37-38,116-117) — rest of struct verified alive.

Task 5 (Wave 3): complete. Edits: driver.hpp (6 dead members; getPID kept),
AimWorker.h Shutdown(), SecurityGuard IsShuttingDown(), ConfigManager
ResetToDefaults(), RoomInfo.h GetMostPlayedRoad+GetHeroRoad (GetAchievement
Title KEPT — audit error), GameSDK.h retriDamage+skillBaseByGuid (sNamePtr
KEPT — audit error), LOGW from global.h+NazgGUI.h (LOGD KEPT — audit error),
Offsets_Updated.h 22 constants + stale comment block, Unity.h getPosition+
TMatrix+iTransform* cluster (WorldToScreen KEPT), Il2CppCollections.h
Array<T>, JavaFunc.cpp/.h 8 dead methods + init(JavaVM*) + TouchAction
(init(char**) KEPT via default args), hack.h FovGuardState lastScaleLo/
scaleLoValid. Verify: ./build.sh exit 0; then ./build.sh --clean exit 0,
26 units, Install line present (final_clean_build.log).

Task 6 (final review): self-review pass over all edits — backup archives
complete, Android.mk/xdl/MonoString refs gone, binary has 0 xdl symbols,
no dangling references to removed basenames in sources. Reports updated
with corrections. Ruling: no subagent tool for fresh review; self-review
recorded here per executing-plans fallback.

Waves 1-3 complete.

Task 7 (Wave 4 — user approved "Remove everything incl. OffsetStore read
path"): complete. Removed:
- AimWorker.h file + hack.h include (engine deleted below)
- DroneHeightGuard.h file + hack.h include + tests/drone_height_guard.cpp
- hack.h Ling cluster: kLing_* constants, g_SwordState, g_dbgHeals,
  LingSkillDrag, UpdateAutoSwordLing + its draw call
- hack.h Kimmy aim engine: AimTrack/g_aimHistory/AimForget/AimBest/
  g_aimBest/g_aimSelf/AimReset, AimVelocity, AimConsider, PHASE4/5 block
  (AimAngle/AimDragRadius/AimEngage/AimUiKeySkill/AimReadGameDir/
  AimHealCheck/AimDrawMarker), AimConsider/AimForget call sites in scans
  (death-checks kept, AimForget dropped), sword-state overlay block
- hack.h lingBtn/attackBtn: globals, InitRetriButtonsOnce init+position
  updates; KEPT AimIsMonster (used by alive MiniDotIgnored minimap filter)
- features.h: kKimmyLingFeaturesEnabled, Skill::auto_sword, whole Aim
  namespace + Load()/Apply counterparts
- Menu.h: if-constexpr Ling card + else placeholder, Auto Aim (Kimmy Only)
  card, s_adjustWhich==2/==3 slider blocks
- OffsetStore: Get (both overloads), Version, version_ member, ParseHex
  (Apply + Count kept — AuthSession.cpp:108-110)
- Offsets_Updated.h: 7 engine-only offsets (BattleManager_m_RunBullets,
  Bullet_m_Id, Bullet_bulletPos, BattleBridge_uiKeySkill, UIKeySkill_*,
  BattleData_Class)

Verify: ./build.sh exit 0 after fix pass (g_SwordState overlay had one
missed reference — removed, rebuilt); final ./build.sh --clean exit 0, 26
units, Install present (final2_clean_build.log). Zero dangling references
to AimWorker/Aim::/auto_sword/DroneHeightGuard/OffsetStore Get/Version.
Binary MD5 094bee9d59d09682142a0178833722c1 (21315256 bytes, smaller than
pre-Wave-4 21341768). Backups: backup_wave4_edits_2026-12-22.tar.gz.

All waves complete. Ledger closed.



