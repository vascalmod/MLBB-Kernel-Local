
#!/bin/bash

set -e

NDK="/home/gib/Android/Sdk/android-ndk-r26d"
NDK_BUILD="$NDK/build/ndk-build"

PROJECT_DIR="$(cd "$(dirname "$0")" && pwd)"
SH_DIR="$PROJECT_DIR/libs/arm64-v8a"
REMOTE_DIR="/data/local/tmp"

CLEAN=false
PUSH=false

for arg in "$@"; do
    case "$arg" in
        --clean)
            CLEAN=true
            ;;
        --push)
            PUSH=true
            ;;
        -h|--help)
            echo "Usage:"
            echo "  ./build.sh                 Build only"
            echo "  ./build.sh --clean         Clean + build"
            echo "  ./build.sh --push          Push only"
            echo "  ./build.sh --clean --push  Clean + build + push"
            exit 0
            ;;
        *)
            echo "[!] Unknown option: $arg"
            exit 1
            ;;
    esac
done

echo "======================================"
echo "          VASCAL NDK BUILD"
echo "======================================"

# --------------------------------------------------
# BUILD
# --------------------------------------------------

if [ "$PUSH" = false ] || [ "$CLEAN" = true ]; then

    if [ "$CLEAN" = true ]; then
        echo
        echo "[*] Cleaning..."
        "$NDK_BUILD" clean
    fi

    echo
    echo "[*] Building..."
    "$NDK_BUILD" -j"$(nproc)"

    echo
    echo "[+] Build complete."

    # Find generated .sh files
    shopt -s nullglob
    FILES=("$SH_DIR"/*.sh)
    shopt -u nullglob

    if [ ${#FILES[@]} -eq 0 ]; then
        echo "[!] No .sh files found after build."
        exit 1
    fi

    # --------------------------------------------------
    # HASH AFTER BUILD
    # --------------------------------------------------

    echo
    echo "======================================"
    echo "       HASH CHECK AFTER BUILD"
    echo "======================================"

    for file in "${FILES[@]}"; do
        echo
        echo "File: $(basename "$file")"
        echo
        echo "MD5:"
        md5sum "$file"

        echo
        echo "SHA256:"
        sha256sum "$file"
    done
fi

# --------------------------------------------------
# PUSH
# --------------------------------------------------

if [ "$PUSH" = true ]; then

    # --------------------------------------------------
    # ADB CHECK
    # --------------------------------------------------

    echo
    echo "======================================"
    echo "           ADB DEVICE CHECK"
    echo "======================================"

    if ! command -v adb >/dev/null 2>&1; then
        echo "[!] ADB is not installed or not in PATH."
        exit 1
    fi

    DEVICE_COUNT=$(adb devices | awk 'NR>1 && $2=="device" {count++} END {print count+0}')

    if [ "$DEVICE_COUNT" -eq 0 ]; then
        echo "[!] No authorized ADB device found."
        echo
        adb devices
        echo
        echo "[!] Connect your device and enable USB debugging."
        exit 1
    fi

    echo "[+] ADB device found."

    # --------------------------------------------------
    # FIND FILES
    # --------------------------------------------------

    echo
    echo "[*] Searching for .sh files:"
    echo "    $SH_DIR"

    if [ ! -d "$SH_DIR" ]; then
        echo "[!] Directory does not exist:"
        echo "    $SH_DIR"
        exit 1
    fi

    shopt -s nullglob
    FILES=("$SH_DIR"/*.sh)
    shopt -u nullglob

    if [ ${#FILES[@]} -eq 0 ]; then
        echo "[!] No .sh files found."
        exit 1
    fi

    echo
    echo "[*] Found ${#FILES[@]} .sh file(s):"

    for file in "${FILES[@]}"; do
        echo "    $(basename "$file")"
    done

    # --------------------------------------------------
    # HASH BEFORE PUSH
    # --------------------------------------------------

    echo
    echo "======================================"
    echo "        HASH CHECK BEFORE PUSH"
    echo "======================================"

    for file in "${FILES[@]}"; do
        filename="$(basename "$file")"

        echo
        echo "File: $filename"

        LOCAL_MD5=$(md5sum "$file" | awk '{print $1}')
        LOCAL_SHA256=$(sha256sum "$file" | awk '{print $1}')

        echo "MD5:    $LOCAL_MD5"
        echo "SHA256: $LOCAL_SHA256"
    done

    # --------------------------------------------------
    # PUSH
    # --------------------------------------------------

    echo
    echo "======================================"
    echo "             ADB PUSH"
    echo "======================================"

    for file in "${FILES[@]}"; do
        filename="$(basename "$file")"

        echo
        echo "-> $filename"

        adb push "$file" "$REMOTE_DIR/"
    done

    echo
    echo "[+] Push complete."

    # --------------------------------------------------
    # HASH AFTER PUSH / DEVICE
    # --------------------------------------------------

    echo
    echo "======================================"
    echo "       DEVICE HASH VERIFICATION"
    echo "======================================"

    VERIFY_FAILED=false

    for file in "${FILES[@]}"; do
        filename="$(basename "$file")"
        remote_file="$REMOTE_DIR/$filename"

        echo
        echo "File: $filename"

        # Local hashes
        LOCAL_MD5=$(md5sum "$file" | awk '{print $1}')
        LOCAL_SHA256=$(sha256sum "$file" | awk '{print $1}')

        # Device hashes
        DEVICE_MD5=$(adb shell "md5sum '$remote_file'" | tr -d '\r' | awk '{print $1}')
        DEVICE_SHA256=$(adb shell "sha256sum '$remote_file'" | tr -d '\r' | awk '{print $1}')

        echo
        echo "LOCAL:"
        echo "  MD5:    $LOCAL_MD5"
        echo "  SHA256: $LOCAL_SHA256"

        echo
        echo "DEVICE:"
        echo "  MD5:    $DEVICE_MD5"
        echo "  SHA256: $DEVICE_SHA256"

        echo

        # MD5 comparison
        if [ "$LOCAL_MD5" = "$DEVICE_MD5" ]; then
            echo "[+] MD5: PASS"
        else
            echo "[!] MD5: FAIL"
            VERIFY_FAILED=true
        fi

        # SHA256 comparison
        if [ "$LOCAL_SHA256" = "$DEVICE_SHA256" ]; then
            echo "[+] SHA256: PASS"
        else
            echo "[!] SHA256: FAIL"
            VERIFY_FAILED=true
        fi
    done

    # --------------------------------------------------
    # FINAL RESULT
    # --------------------------------------------------

    echo
    echo "======================================"

    if [ "$VERIFY_FAILED" = true ]; then
        echo "       VERIFICATION FAILED"
        echo "======================================"
        exit 1
    else
        echo "       VERIFICATION PASSED"
        echo "======================================"
        echo "[+] Local and device files match."
    fi
fi

echo
echo "======================================"
echo "                DONE"
echo "======================================"

