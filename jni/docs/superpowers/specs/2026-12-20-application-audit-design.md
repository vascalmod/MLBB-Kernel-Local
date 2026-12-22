# Android application audit and incremental refactor

## Intent and constraints

Reduce crashes, silent data loss, unnecessary work and maintenance costs. Preserve the ARM64 Android 21 C++17 target, profile format, explicit Save action and existing UI behavior on successful operations. Limit changes to general application infrastructure. Exclude game manipulation, evasion, generated dumps and vendored code.

## Approaches

Conservative cleanup would leave cross-module failures unresolved. A rewrite would make regressions difficult to isolate. Use the incremental approach for the selected comprehensive scope: verify one failure path at a time, then test each change independently.

## Work and acceptance criteria

1. Identify first-party build inputs, available NDK and baseline diagnostics. Keep build outputs separate from existing artifacts. Compare first-party warnings before and after changes.
2. Trace settings from the UI through ConfigManager and Preferences. Serialize before touching disk, write to a unique sibling temporary file, check writes and close, then atomically replace the destination. Clean up failures. Return failure through Flush and Save; only advance the saved snapshot on success. Verify round-trip, failed replacement, retained edits and retry against disposable profiles.
3. Trace UI, input, JNI and network ownership across initialization, early returns and shutdown. Confirm backend cleanup contracts before changing frame handling. Check callback lifetimes and resource release on normal and failed startup. Exercise applicable paths with host tests or on-device checks.
4. Check suspected duplicates against includes, build inputs and conditional compilation. Keep uncertain candidates listed for review. Remove only proven redundant code, rebuilding after each batch.
5. Measure UI frame times, CPU and memory under comparable conditions before and after performance changes. Defer optimizations without a reproducible baseline. Report host-only results separately from Android checks and list any missing tools or device coverage.

## Implementation discretion

Choose local helper boundaries and test harnesses based on available tooling. Avoid new runtime dependencies. Report findings with source locations, evidence, change status and remaining uncertainty.
