# Drone View Removal Report

Date: 2026-12-22
Task: Completely remove the existing Drone View feature from the MLBB project —
all implementations, offsets, camera logic, config, UI, references, and
connected blocks — then verify with a residual scan and a full clean build.

## Scope decision (important)

The Drone View feature had **two implementations**, both removed:

1. **Legacy V1/V2 path** (`main.cpp`) — unguarded per-frame writes:
   - `EnableDrone` → `Write<float>(camera + OFFSET_CAM_FOV, FieldView)`
   - `EnableDroneV2` → `Write<float>(camera + 0xD8, DroneHeight)`
2. **Guarded FOV "Camera Zoom" system** (`hack.h`) — the modern
   fail-closed implementation, documented in the changelog/specs as
   "Drone View: guarded write path", whose kill switch logged
   `"Drone View disabled: camera validation failed"` and whose only UI was the
   Menu page section titled "Drone Camera" containing the single
   "Camera Zoom" slider wired to `Features::FOV::target`.

The prior dead-code audit note ("preserve FOV") classified FOV as a separate
feature; verification proved it is Drone View's guarded implementation (UI
header, kill log, changelog, and the `drone-view-guarded-write-path` spec all
target the FOV path). FOV had zero non-drone consumers, so per the user's
"completely remove" instruction it was removed as well.

## Files modified

| File | Change |
|---|---|
| `jni/main.cpp` | Removed `EnableDrone`/`FieldView`/`EnableDroneV2`/`DroneHeight` globals; removed both per-frame drone writes; removed the ESP-tab "DRONE CAMERA" UI block (V1/V2 checkboxes + FOV/Height sliders); tab subtitle "Visual overlays & drone camera" → "Visual overlays" |
| `jni/hack/hack.h` | Removed `#include FovProjectionPolicy.h`, `#include FovSmoothing.h`; forward decl of `setFieldOfView`; `FovGuardState` struct + `g_fovGuard`; `ResetFovWriteCache`, `FovGuardKill`, `FovGuardFailure`, `ReadFovValue`, `IsSaneCameraFov`, `ResolveLiveCamera`, `ConfirmProjectionDirtyPair`, `RestoreFieldOfView`, `ResetPointersWithFovRestore`, `WriteFovFloatIfChanged`, `setFieldOfView`; the FOV smoothing block in the battle loop; FOV lines in `Pointers_t::Reset()`; 10 `ResetPointersWithFovRestore()` call sites replaced with plain `ptrs.Reset()` (6 in `GetMatrix()`, 4 in the render loop) |
| `jni/native-lib.cpp` | Worker module-base reset path: `Hack::ResetPointersWithFovRestore()` → `Hack::ptrs.Reset()` |
| `jni/hack/features.h` | Removed `Features::FOV` namespace (`active`, `origin`, `target`), the session-only load comment, and `FOV::active = FOV::target > 0` in `LoadFromPrefs()` |
| `jni/renderer/Menu.h` | Removed the "Drone Camera" section (header + "Camera Zoom" slider card) and the `if (Features::FOV::active) n++;` active-feature count line |
| `jni/hack/Offsets_Updated.h` | Removed `Camera_m_fieldOfView` (0x154), `Camera_m_projectionDirtyFlags` (0x4E0), `Camera_m_projectionDirtyByte` (0x4E1) and their recovery comment block |
| `jni/docs/CHANGELOG.md` | Removed the four historical Drone View sections; added the removal entry |

## Files deleted

- `jni/hack/FovProjectionPolicy.h`
- `jni/hack/FovSmoothing.h`
- `jni/tests/fov_projection_policy.cpp`
- `jni/tests/fov_smoothing.cpp`
- `jni/docs/superpowers/specs/2026-12-22-drone-view-least-detection-design.md`
- `jni/docs/superpowers/plans/2026-12-22-drone-view-guarded-write-path.md`
- `jni/docs/superpowers/plans/2026-12-22-drone-view-least-detection-plan.md`

(`DroneHeightGuard.h` and `tests/drone_height_guard.cpp` were already removed
during the dead-code audit Wave 4 on 2026-12-22.)

## Config / preferences

Drone View persisted no preference keys: `Features::FOV::target` was
session-only by design (never saved, never restored), and the legacy V1/V2
globals had no `g_Preferences` bindings. Nothing to purge from
`Preferences`/saved profile data.

## Preserved shared camera plumbing (verified not drone-exclusive)

- `ptrs.CameraInternal` and `Camera_m_matrix` (0x2DC) — used by
  `GetMatrix()` for the ESP WorldToScreen path.
- `Il2CppInternal` (0x10), `TypeInfo2StaticFields` (0xA8) — used by the
  shared pointer chains.
- `GetMainCamera()` and `OFF_CAM(SmoothFollow)` / `OFF_CAM(ViewMatrix)` in
  `main.cpp` — used to build `_vMatrix` for ESP drawing.
- `Pointers_t::Reset()`, `ValidatePointers()` — shared pointer lifecycle.

## Residual scan

Case-insensitive searches over `jni/` (excluding `full_dump/`, build `obj/`,
and audit backups) for `drone`, `FovGuard`, `FovSmoothing`, `FovProjection`,
`Features::FOV`, `setFieldOfView`, `EnableDrone`, `DroneHeight`, `FieldView`,
`RestoreFieldOfView`, `WriteFovFloatIfChanged`, `Camera_m_fieldOfView`,
`Camera_m_projectionDirty`, and related symbols: **zero hits** in code,
headers, and build files. Only remaining drone references are historical
records: this report, the audit ledger (`docs/audit/`), and the removal entry
in `docs/CHANGELOG.md`.

## Build verification

- `./build.sh --clean` (ndk-build, NDK r26d, arm64-v8a): **exit 0**,
  run twice consecutively — reproducible.
- Compiler output: **0 errors, 0 warnings**.
- Binary: `libs/arm64-v8a/MLBB-S43-1.1.0.sh`, 21,306,960 bytes
  (baseline before removal: 21,315,256 → 8,296 bytes smaller).
- MD5: `ff45aa7d502d511853bce645b0c42604`
- SHA256: `9bca46b5c3c65bbedcba18195da5942698f0d071edf159ad79106db3658c2cb2`

## Post-removal regression fix (2026-12-22, follow-up)

- **Bug found and fixed**: the mechanical replacement of the 4 render-loop
  `ResetPointersWithFovRestore()` call sites changed semantics at one site.
  The original `if (!ptrs.ValidatePointers()) { if (!ResetPointersWithFovRestore()) return; }`
  **fell through** after a successful reset and continued rendering the
  frame; the sed'd version `ptrs.Reset(); return;` early-returned and
  skipped the entire frame whenever pointer validation failed (transient
  during scene transitions). Restored fall-through at that site
  (`hack.h` render-loop entry, `ptrs.Reset()` without `return`).
- The other 3 sites had an unconditional `return;` immediately after the
  call, so behavior was already identical; removed the dead duplicate
  `return;` lines left by the sed for cleanliness.
- Rebuilt `./build.sh --clean`: exit 0, 0 warnings/errors.
  Binary: `libs/arm64-v8a/MLBB-S43-1.2.0.sh`, 21,306,960 bytes.
  MD5: `9f2b30de696f33a5d9e2c65aed5a70ff`.

## ESP opacity follow-up (2026-12-22)

User reported all ESP (including minimap hero icons) appearing ~50% dimmer
after the removal. Investigation against the pre-removal backup
(`backup_drone_removal_2026-12-22.tar.gz`, diffed line-by-line):

- **No draw or alpha-related line changed.** All ESP colors are explicit
  `IM_COL32(..., 255/230/220)` constants; the drone diff touched zero of
  them. Minimap hero icon draws (`DrawHeroIcon`, both the foreground
  system in `main.cpp` and the `IconManager` background system in
  `hack.h`) were untouched.
- ImGui `style.Alpha` (the only "opacity" control in the code, a
  session-scoped slider in the Settings tab) does **not** affect
  `GetBackgroundDrawList()`/`GetForegroundDrawList()` draws — only
  widgets/windows. It is not persisted and resets to 1.0 each process.
- The renderer backend (stock ImGui OpenGL3) was not modified.
- Conclusion: nothing in the removal diff can halve drawlist opacity.
  Most likely explanations: the Settings "UI Opacity" slider state,
  perceptual change from the removed camera zoom, or game/device state.
  A/B test available: rebuild the baseline binary from the backup
  tarball and compare on device.

## Limitations

- The directory is **not a git repository**, so no diff review was possible;
  verification relied on the pre-edit backup, grep scans, and clean builds.
- No device smoke test was run (out of scope; no approved in-game test).

## Rollback

Pre-edit snapshot: `jni/docs/audit/backup_drone_removal_2026-12-22.tar.gz`
(tar over the repo root restores all touched and deleted files).
