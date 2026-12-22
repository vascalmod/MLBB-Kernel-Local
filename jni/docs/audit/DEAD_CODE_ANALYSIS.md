# DEAD_CODE_ANALYSIS — in-file dead symbols (files stay, code removed in Wave 3)

STATUS: all items below were verified by grep immediately before removal and
the tree rebuilds clean (`./build.sh --clean`, 26 units, exit 0).

Corrections vs. the original inline audit (caught during Wave 3 verification):
- GetAchievementTitle — ALIVE (renderer/Menu.h:1078). Kept.
- RoomData_t::sNamePtr — ALIVE (only producer of sName(), which has callers
  at RoomInfo.h:642/655/658, Menu.h:1049). Kept.
- LOGD — ALIVE (hack.h:1077). Kept; only LOGW removed (0 callers).
- FovGuardState — only lastScaleLo + scaleLoValid removed (set-never-read);
  lastAspectOut/lastScaleHi/lastProjResult NOT removed (read in write-gate
  logic at hack.h writeFlags/writeByte); audit had listed them dead, grep
  showed reads.

| # | File | Dead item (removed) | Notes |
|---|---|---|---|
| 1 | driver.hpp | init_key, get_driver, getDirectory, get_driver_path, get_fd, is_open | getPID + inline pid kept (SyscallBackend.cpp:36) |
| 2 | hack/AimWorker.h | AimWorker::Shutdown() | `shutdown` atomic kept (Worker loop reads it) |
| 3 | security/SecurityGuard.h/.cpp | IsShuttingDown() | 0 callers |
| 4 | utils/ConfigManager.h | ResetToDefaults() | 0 callers |
| 5 | hack/RoomInfo.h | GetMostPlayedRoad, GetHeroRoad | GetAchievementTitle kept (see corrections) |
| 6 | hack/GameSDK.h | ShowSkillCompReader::retriDamage, skillBaseByGuid | only caller of each was the other; hack.h walks inline; skillNeedLevel/skillData/skillElement kept |
| 7 | global.h + NazgGUI/NazgGUI.h | LOGW macro | LOGD kept (see corrections); LOGI/LOGE kept |
| 8 | hack/Offsets_Updated.h | 22 constants: Camera_m_proj{AspectIn,AspectOut,Src,GateFit,Pack,Result,ScaleHi,ScaleLo,SizeSrc,projectionMode}, CData_Skill_Element_m_Value{2,3,4,5}, RoomData_{bRoomLeader,country,iHeroPowerLevel,iHeroUseCount,sCountry,sSquad,vAllPlayerTitle,vTitle} + stale "Server-table keys unused" comment block | 0 refs outside file verified per-symbol |
| 9 | unity/Unity.h | Unity::getPosition + TMatrix + iTransformAccess + iTransformData | dead cluster: getPosition was the only consumer; WorldToScreen kept (10+ callers) |
| 10 | unity/Il2CppCollections.h | Array<T> | List<T>/Dictionary kept (heavily used) |
| 11 | Jenv/JavaFunc.cpp/.h | injectTouchEvent, getView, checkView, getSurface, removeView, loop, destroyNativeWindow, init(JavaVM*), TouchAction enum | init(char**,uint8_t) KEPT — live via default args at native-lib.cpp:240; GetJavaVM kept (in scope only when used) |
| 12 | hack/hack.h FovGuardState | lastScaleLo, scaleLoValid (fields + resets) | see corrections |

## Alive-but-flagged (no action)

- utils/Utils.h contains many inline helpers; only utf16_to_utf8, WriteFile
  et al. confirmed used. Left intact: header-only, zero cost, removal risk
  high for marginal gain.
- Two `ptrs` globals (Hack::ptrs hack.h:109, global Ptrs_t ptrs
  RoomInfo.h:421) — both used; rename suggestion only, not dead code.

