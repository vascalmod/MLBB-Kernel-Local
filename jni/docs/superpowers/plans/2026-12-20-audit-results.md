# Application audit results

The workspace is not a Git checkout. Changes were made in place and self-reviewed. Build outputs were isolated under `/tmp/opencode`.

- Profile transaction: reproduced false success on missing parent. The host test passed after changing Save to propagate replacement failures. Dirty checks compare JSON directly, avoiding a serialization round trip and preserving dirty status on invalid UTF-8. Run `g++ -std=c++17 -Wall -Wextra -Werror -Iutils -Iinclude tests/profile_save.cpp utils/Preferences.cpp -o /tmp/opencode/profile_save && /tmp/opencode/profile_save` from jni.
- UI: temporary extracted-button harness failed before and passed after the scope change. Startup, native-window ownership, context reset, frame exit and join checks were source-level only. InputManager joins before descriptor cleanup. The joined application worker can delay exit by its remaining sleep (up to five seconds) plus any blocking work.
- Cleanup: removed unused preference flag, redundant directory-name check and duplicate EGL query. Retained alternate menu and driver include path pending confirmation of other build variants.
- Build: initial missing headers prevented a baseline comparison. After both appeared, NDK r26d linked ARM64 successfully. The app was not running during the device check. No runtime performance comparison or device teardown test.
- Follow-up: verify input callbacks touching UI state across threads, nullable JNI clipboard results and local references in Jenv/JavaFunc.cpp, download write/close failures in net/HttpsClient.cpp, and direct profile creation/reset writes in utils/ConfigManager.h. Atomic replacement covers explicit Save, not power-loss durability.
