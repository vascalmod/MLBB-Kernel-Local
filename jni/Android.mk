LOCAL_PATH := $(call my-dir)

# Version and file tag come from Version.h; filename is MLBB-S43-1.0.0.sh.
CHEAT_VER := $(shell grep -oE '"[^"]+"' $(LOCAL_PATH)/Version.h | head -1 | tr -d '"')
FILE_TAG := $(shell grep -oE '"[^"]+"' $(LOCAL_PATH)/Version.h | sed -n '2p' | tr -d '"')

# ==================================================
# 0. Auth/TLS prebuilt libraries
# ==================================================
include $(CLEAR_VARS)
LOCAL_MODULE := crypto_prebuilt
LOCAL_SRC_FILES := libs/arm64-v8a/libcrypto.a
include $(PREBUILT_STATIC_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := ssl_prebuilt
LOCAL_SRC_FILES := libs/arm64-v8a/libssl.a
include $(PREBUILT_STATIC_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := curl_prebuilt
LOCAL_SRC_FILES := libs/arm64-v8a/libcurl.a
include $(PREBUILT_STATIC_LIBRARY)

# ==================================================
# 1. Main Executable
# ==================================================
include $(CLEAR_VARS)

LOCAL_MODULE := MLBB-$(FILE_TAG)-$(CHEAT_VER).sh

# -------------------------------------------------
# Core sources
# --------------------------------------------------
LOCAL_SRC_FILES := \
    native-lib.cpp \
    hack/icon/IconManager.cpp \
    Jenv/JavaFunc.cpp \
    ELF/elf_util.cpp \
    utils/Preferences.cpp \
    auth/GameIdentity.cpp \
    auth/TokenVerifier.cpp \
    auth/OffsetStore.cpp \
    auth/AuthSession.cpp \
    auth/Trust.cpp \
    security/SecurityGuard.cpp \
    net/HttpsClient.cpp \
    net/ApiClient.cpp \
    net/Updater.cpp

# --------------------------------------------------
# Memory backend sources (GLOB, phase 2 adds engines)
# --------------------------------------------------
MEM_SRC := $(wildcard $(LOCAL_PATH)/mem/*.cpp)
LOCAL_SRC_FILES += $(MEM_SRC:$(LOCAL_PATH)/%=%)

# --------------------------------------------------
# ImGui sources (GLOB; demo + stdlib excluded — unused)
# --------------------------------------------------
IMGUI_SRC := $(wildcard $(LOCAL_PATH)/ImGui/*.cpp)
IMGUI_SRC := $(filter-out $(LOCAL_PATH)/ImGui/imgui_demo.cpp $(LOCAL_PATH)/ImGui/imgui_stdlib.cpp,$(IMGUI_SRC))
LOCAL_SRC_FILES += $(IMGUI_SRC:$(LOCAL_PATH)/%=%)

# --------------------------------------------------
# NazgGUI sources (GLOB)
# --------------------------------------------------
NAZG_GUI_SRC := $(wildcard $(LOCAL_PATH)/NazgGUI/*.cpp)
LOCAL_SRC_FILES += $(NAZG_GUI_SRC:$(LOCAL_PATH)/%=%)

# --------------------------------------------------
# Input sources (GLOB)
# --------------------------------------------------
INPUT_SRC := $(wildcard $(LOCAL_PATH)/input/*.cpp)
LOCAL_SRC_FILES += $(INPUT_SRC:$(LOCAL_PATH)/%=%)

# ==================================================
# Include directories
# ==================================================
LOCAL_C_INCLUDES := \
    $(LOCAL_PATH) \
    $(LOCAL_PATH)/ImGui \
    $(LOCAL_PATH)/renderer \
    $(LOCAL_PATH)/unity \
    $(LOCAL_PATH)/hack/icon \
    $(LOCAL_PATH)/utils \
    $(LOCAL_PATH)/NazgGUI \
    $(LOCAL_PATH)/input \
    $(LOCAL_PATH)/driver \
    $(LOCAL_PATH)/Jenv \
    $(LOCAL_PATH)/ELF \
    $(LOCAL_PATH)/include \
    $(LOCAL_PATH)/include/curl \
    $(LOCAL_PATH)/include/openssl

# ==================================================
# Compiler flags
# ==================================================
LOCAL_CPPFLAGS := \
    -std=c++17 \
    -Wno-error=format-security \
    -fvisibility=hidden \
    -ffunction-sections \
    -fdata-sections \
    -w \
    -fpermissive \
    -O3 \
    -fexceptions \
    -frtti

LOCAL_CFLAGS := \
    -Wno-error=format-security \
    -fvisibility=hidden \
    -ffunction-sections \
    -fdata-sections \
    -w \
    -O3

# ==================================================
# Linker flags
# ==================================================
LOCAL_LDFLAGS := \
    -Wl,--hash-style=both \
    -Wl,--gc-sections \
    -Wl,--push-state,--no-as-needed,-latomic,--pop-state

# --------------------------------------------------
# Dependency Linking
# --------------------------------------------------
LOCAL_LDLIBS := \
    -landroid \
    -llog \
    -lEGL \
    -lGLESv2 \
    -lGLESv3 \
    -lz \
    -ldl

# ==================================================
# Auth/TLS static libraries
# ==================================================
LOCAL_STATIC_LIBRARIES := curl_prebuilt ssl_prebuilt crypto_prebuilt

# ==================================================
# 2. Build executable
# ==================================================
include $(BUILD_EXECUTABLE)
