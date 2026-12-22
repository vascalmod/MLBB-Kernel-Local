//
// Created by Carl Fritz Sudila on 6/28/25.
//

#ifndef NAZG_MOD_NAZGGUI_H
#define NAZG_MOD_NAZGGUI_H

#include "imgui.h"
#include "imgui_internal.h"
#include "imgui_impl_android.h"
#include "imgui_impl_opengl3.h"
#include "TouchHelper.h"
#include "JavaFunc.h"
#include "Preferences.h"

#include <android/log.h>
#include <android/native_window.h>
#include <utility>
#include <EGL/egl.h>
#include <GLES3/gl3.h>

#define LOG_TAG "VascalLOG"

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO,LOG_TAG,__VA_ARGS__)
#define LOGD(...) __android_log_print(ANDROID_LOG_DEBUG,LOG_TAG,__VA_ARGS__)
#define LOGW(...) __android_log_print(ANDROID_LOG_WARN,LOG_TAG,__VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR,LOG_TAG,__VA_ARGS__)

class NazgGUI {

private:
    NazgGUI() = default;

    bool m_State;
    int m_ScreenWidth;
    int m_ScreenHeight;
    int m_Orientation;
    int m_GLWidth;
    int m_GLHeight;
    float m_Scale;

    EGLDisplay m_EGLDisplay;
    EGLSurface m_EGLSurface;
    EGLContext m_EGLContext;
    ImGuiContext *m_ImGUIContext;
    ANativeWindow *m_NativeWindow;
    JavaFunc::DisplayInfo m_DisplayInfo;

    inline static bool s_HideRecord = Preferences::Get().get<bool>("hide_record");

public:
    NazgGUI(const NazgGUI&) = delete;

    static NazgGUI& Get();
    bool Initialize();
    void UnInitialize();
    void BeginFrame();
    void EndFrame();

    void setOrientation(const int& orientation) {  m_Orientation = orientation; }
    int getScreenWidth() { return m_ScreenWidth; }
    int getOrientation() { return m_Orientation; }
    void setScreenWidth(const int& width) { m_ScreenWidth = width; }
    int getScreenHeight() { return m_ScreenHeight; }
    float getScale() { return m_Scale; }
    void setScreenHeight(const int& height) { m_ScreenHeight = height; }
    bool isRunning() { return m_State; }
    Vector2 getScreen() { return Vector2(m_ScreenWidth, m_ScreenHeight); }

};

#endif //NAZG_MOD_NAZGGUI_H
