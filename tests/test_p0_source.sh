#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
GUI="$ROOT/jni/NazgGUI/NazgGUI.cpp"
RUN_SH="$ROOT/run.sh"
VERSION_H="$ROOT/jni/Version.h"

fail() {
    echo "FAIL: $1" >&2
    exit 1
}

if grep -q 'createNativeWindow(m_GLWidth, m_GLWidth' "$GUI"; then
    fail "NazgGUI.cpp passes m_GLWidth as both window width and height"
fi

grep -q 'createNativeWindow(m_GLWidth, m_GLHeight, s_HideRecord, false);' "$GUI" \
    || fail "NazgGUI.cpp must create the native window with m_GLWidth and m_GLHeight"

version="$(grep -oE '"[^"]+"' "$VERSION_H" | head -1 | tr -d '"')"
tag="$(grep -oE '"[^"]+"' "$VERSION_H" | sed -n '2p' | tr -d '"')"
expected_name="MLBB-${tag}-${version}.sh"

grep -Fq "/data/local/tmp/${expected_name}" "$RUN_SH" \
    || fail "run.sh does not launch the Android.mk artifact name ${expected_name}"

echo "PASS: P0 source regressions"
