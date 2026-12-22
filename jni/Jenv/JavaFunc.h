#pragma once
#include <cstdint>
#include <jni.h>
#include <string>

namespace JavaFunc {
    struct DisplayInfo {
        int width;
        int height;
        int orientation;
    };


    int init(char** jvm_options = nullptr, uint8_t jvm_nb_options = 0);

    JNIEnv* GetJavaEnv();

    JavaVM* GetJavaVM();

    DisplayInfo getDisplayInfo();

    std::string getClipboardText();

    bool setClipboardText(const std::string& text);

    jobject createNativeWindow(int width, int height, bool hide, bool secure);
}
