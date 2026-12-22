# DEPENDENCY_MAP — edges that constrain removal

## Removal-sensitive edges (each removal wave breaks these deliberately)

```
native-lib.cpp:12 ──#include──▶ xdl/include/xdl.h        (Wave 1: remove include with xdl/)
Android.mk LOCAL_SRC_FILES ──▶ unity/MonoString.cpp      (Wave 1: remove from list with file)
Android.mk ImGui/*.cpp wildcard ──▶ imgui_demo.cpp       (Wave 2: exclude)
Android.mk ImGui/*.cpp wildcard ──▶ imgui_stdlib.cpp     (Wave 2: exclude)
```

## Cross-directory / cross-project edges (MUST PRESERVE)

```
jni/security/SecurityGuard.cpp ──#include──▶ ../ANTI_CRACK/Patrick/AntiChangePanel.h
    (parent MLBB_Kernel_Local/ANTI_CRACK/, 7 files — do not touch)

jni/Jenv/JavaFunc.cpp:13 ──#include──▶ Jenv/classes.h    (classes2.h is the orphan dup)

skill_mlbb: UltIcon.h ──▶ UltIcons.h (ALIVE chain — only SkillIcons.h is orphaned)

hack/hack.h ──#include──▶ DroneHeightGuard.h, AimWorker.h  (dormant-by-design, Wave 4)

net/ApiClient/Updater ──▶ HttpsClient ──▶ prebuilt libcurl/libssl/libcrypto.a
    (headers in jni/include/{curl,openssl} — keep)

auth/AuthSession.cpp:108-110 ──▶ OffsetStore::Apply() + Count()
    (Get()/Version() unused but kept pending Wave 4 decision)

parent run.sh ──runs──▶ libs/arm64-v8a/MLBB-S43-<ver>.sh (stale 1.0.0 ref, Wave 2 fix)
```

## Inclusion graph of removed orphans (proves 0 reverse edges)

Every Wave-1 candidate was grepped across jni/ (excluding itself) and the
parent project for its basename: 0 hits. MonoString.cpp appears in
Android.mk only. xdl symbols appear only in the dead include.
