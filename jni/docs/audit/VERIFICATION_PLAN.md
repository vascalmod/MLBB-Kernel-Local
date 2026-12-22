# VERIFICATION_PLAN

## Baseline (captured before any change)

- `./build.sh` exit 0 (incremental), artifact
  libs/arm64-v8a/MLBB-S43-1.1.0.sh, MD5 e00de74a0c023eb9502316ece28f3484,
  SHA256 09cf8f7cbed8b8ce53799ac6698a48a0c3578ec6a8eb55798864a9282de41980
- Log: /tmp/opencode/baseline_build.log

## Per-wave gates

| Gate | Command | Pass criteria |
|---|---|---|
| G1 configure | `./build.sh` | exit 0, "Build complete" |
| G2 artifact | ls libs/arm64-v8a/MLBB-S43-1.1.0.sh | file regenerated, hash printed |
| G3 no-missing-source | build log | no "No rule to make target" / missing file errors |
| G4 link | build log | "Install :" line present (executable linked, gc-sections ran) |
| G5 symbol sanity | nm/grep for xdl_* in binary | 0 xdl symbols after Wave 1 |
| G6 orphan absence | grep for deleted basenames across jni/ + Android.mk | 0 references |

## Post-Wave-4 (future, if approved)

- Device smoke: ./build.sh --push, boot flow on device (per exit_both_adb.sh
  harness), menu opens, auth handshake passes, FOV feature writes camera.

## Verification ledger

Recorded in progress.md alongside each wave.
