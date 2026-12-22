# Application audit implementation plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Preserve settings on failure and verify application lifecycle and cleanup candidates.

**Architecture:** Propagate save status from Preferences through ConfigManager to the existing UI. Audit independent lifecycle paths separately and gate cleanup on build evidence.

**Tech Stack:** C++17, Android NDK r26d, ImGui, host GCC.

**Spec:** `docs/superpowers/specs/2026-12-20-application-audit-design.md`

## Global Constraints

ARM64 Android 21, explicit Save, existing JSON format, no new runtime dependencies. General application infrastructure only. Keep outputs outside source directories.

## Review Focus

- Missing parent: report failure.
- Serialization error: preserve old bytes.
- Replacement denied: remove temporary file.
- Retry: persist staged edits and clear dirty status.
- Successful click: maintain balanced ImGui scopes.

### 1. Profile transaction

- [ ] Reproduce missing mutex declaration with `g++ -std=c++17 -Wall -Wextra -fsyntax-only -Iutils -Iinclude utils/Preferences.cpp`. Include `<mutex>` directly in `utils/Preferences.h`.
- [ ] Create `tests/profile_save.cpp` using a temporary ConfigManager::Dir() and Active() profile. Verify `!ConfigManager::Save()` with missing parent, invalid UTF-8 and directory destination. Assert previous bytes and Snapshot unchanged, no sibling residue and staged values retained. Restore valid destination and assert `Save() && !IsDirty()` and reload equality.
- [ ] Run `g++ -std=c++17 -Iutils -Iinclude tests/profile_save.cpp utils/Preferences.cpp -o /tmp/opencode/profile_save` then `/tmp/opencode/profile_save`; expect false success before patch.
- [ ] In `utils/Preferences.cpp` serialize before mkstemp, check partial writes, interrupted writes and close, rename only on success, unlink failed temporary files. Return bool from save() and Flush() in `utils/Preferences.h`. In `utils/ConfigManager.h` return false before TakeSnapshot on failure. Repeat host test expecting exit 0.

### 2. UI and lifecycle

- [ ] Trace `renderer/Menu.h:1383-1395` for clean, failed and successful clicks. Reproduce unmatched EndDisabled on dirty-to-clean transition. Pair BeginDisabled(!s_dirty) with unconditional EndDisabled. Verify balanced scopes for all three cases.
- [ ] Check `native-lib.cpp`, `NazgGUI/`, `input/`, `Jenv/` and `net/` for cleanup on failed initialization, early return and normal exit. Record ownership and reproduce failures in isolated tests before editing. Verify no callbacks after teardown and no duplicate releases.

### 3. Cleanup and verification

- [ ] Check Android.mk source lists, generated dependencies and conditional includes for `renderer/fonts/Menu.h` and `driver/`. Retain uncertain code. Compare baseline and final ARM64 builds with `/home/gib/Android/Sdk/android-ndk-r26d/ndk-build -C .. NDK_OUT=/tmp/opencode/audit-obj NDK_LIBS_OUT=/tmp/opencode/audit-libs`; record new warnings and failures.
- [ ] Check `adb devices`. When online compare identical settings-screen sessions for CPU, memory and frame time; otherwise report unavailable device coverage. Document results and unresolved findings.
