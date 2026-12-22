# REMOVAL_PLAN — EXECUTED 2026-12-22

Backup before any deletion:
`jni/docs/audit/backup_pre_cleanup_2026-12-22.tar.gz` (28 entries, 23 MB)
`jni/docs/audit/backup_wave3_edits_2026-12-22.tar.gz` (files edited in Wave 3)
Restore = untar over repo root.

Execution status: Waves 1-4 COMPLETE. Final verification:
`./build.sh --clean` exit 0, 26 compile units, artifact regenerated
(MD5 094bee9d59d09682142a0178833722c1). Wave 4 executed 2026-12-22 with
explicit user approval ("Remove everything incl. OffsetStore read path"):
see UNUSED_FILES.md MEDIUM section for the full itemized list.

Backup before any deletion:
`jni/docs/audit/backup_pre_cleanup_<date>.tar.gz` — contains every file
deleted or edited, keyed by relative path. Restore = untar over repo root.

## Wave 1 — SAFE deletions (this wave)

Delete:
- skill_mlbb/SkillIcons.h (146.9 MB)
- skill_mlbb/SkillIcons_loader.h, skill_mlbb/SkillIcons_loader.cpp
- xdl/ (entire directory)
- Jenv/classes2.h
- ImGui/imspinner.h
- renderer/fonts/Menu.h
- NazgGUI/ANativeWindowCreator.h
- unity/MonoString.cpp, unity/MonoString.h
- ImGui/imgui_additional.h
- auth/ServerOffsets.h
- utils/spinlock.h
- jni/prompt.txt (task artifact)

Required companion edits (same wave):
- native-lib.cpp: remove `#include "xdl/include/xdl.h"` (line 12)
- Android.mk: remove `unity/MonoString.cpp \` from LOCAL_SRC_FILES
- Android.mk: remove xdl wildcard block + xdl include dirs (dead refs)

Verify: full rebuild via ./build.sh, exit 0, artifact regenerated.

## Wave 2 — LOW

- Android.mk: exclude imgui_demo.cpp and imgui_stdlib.cpp from the ImGui
  wildcard (explicit filter list)
- includes.h: remove duplicate `<android/log.h>` and `<unistd.h>` includes
- parent run.sh:6: MLBB-S43-1.0.0.sh → MLBB-S43-1.1.0.sh

Verify: full rebuild, exit 0.

## Wave 3 — in-file dead code (see DEAD_CODE_ANALYSIS.md)

Per-file edits: driver.hpp dead methods, AimWorker::Shutdown,
SecurityGuard::IsShuttingDown, ConfigManager::ResetToDefaults,
RoomInfo.h dead helpers, GameSDK.h sNamePtr/retriDamage/skillBaseByGuid,
global.h LOGD/LOGW, Offsets_Updated.h 22 unused constants, unity dead
decls (TMatrix/iTransformAccess/iTransformData/Array<T>), JavaFunc.h 8
dead method declarations, hack.h FovGuardState lastScaleLo+scaleLoValid.

Verify: full rebuild after each batch, exit 0.

## Wave 4 — MEDIUM (NOT executed; requires explicit user decision)

- M1: Kimmy/Ling dormant stack (kKimmyLingFeaturesEnabled=false)
- M2: DroneHeightGuard.h
- M3: OffsetStore::Get()/Version()

## Rollback

Untar backup over repo root, `ndk-build clean`, rebuild.

## Risk classification

- SAFE: 0 includers / 0 callers / not built, verified by grep + rebuild
- LOW: compiled-but-unused or cosmetic; rebuild proves no regression
- MEDIUM: dormant-by-design or future-feature surface — user decision
