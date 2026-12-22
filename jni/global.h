//
// Created by Carl Fritz Sudila on 2/1/25.
//

#ifndef NAZG_MOD_GLOBAL_H
#define NAZG_MOD_GLOBAL_H

#include <EGL/egl.h>
#include <atomic>

inline std::atomic<uintptr_t> g_Module{0};
inline NazgGUI& g_NazgGUI = NazgGUI::Get();
inline Preferences& g_Preferences = Preferences::Get();

#define LOG_TAG AY_OBFUSCATE("VascalLOG")

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO,LOG_TAG,__VA_ARGS__)
#define LOGD(...) __android_log_print(ANDROID_LOG_DEBUG,LOG_TAG,__VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR,LOG_TAG,__VA_ARGS__)

#endif //NAZG_MOD_GLOBAL_H
