//
// Created by Carl Fritz Sudila on 6/28/25.
//
#include "NazgGUI.h"
#include "TouchHelper.h"
#include "fonts/fontawesome.h"
#include "fonts/IconsFontAwesome6.h"
#include "fonts/exo2.h"
#include <android/native_window_jni.h>

NazgGUI& NazgGUI::Get() {
    static NazgGUI s_Instance;
    return s_Instance;
}

bool NazgGUI::Initialize() {

    m_DisplayInfo = JavaFunc::getDisplayInfo(); //android::ANativeWindowCreator::GetDisplayInfo();
    m_ScreenWidth = m_DisplayInfo.width;
    m_ScreenHeight = m_DisplayInfo.height;

    if(m_DisplayInfo.height > m_DisplayInfo.width) {
        m_GLWidth = m_DisplayInfo.height;
        m_GLHeight = m_DisplayInfo.width;
    } else {
        m_GLWidth = m_DisplayInfo.width;
        m_GLHeight = m_DisplayInfo.height;
    }

    auto jwindow = JavaFunc::createNativeWindow(m_GLWidth, m_GLWidth, s_HideRecord, false);
    
    m_NativeWindow = ANativeWindow_fromSurface(JavaFunc::GetJavaEnv(), jwindow);//android::ANativeWindowCreator::Create("NazgGUI", m_GLWidth, m_GLWidth, false, false);
    JavaFunc::GetJavaEnv()->DeleteGlobalRef(jwindow);
    if (m_NativeWindow == nullptr) {
        printf("[-] ANativeWindow create failed\n");
        return false;
    }

    ANativeWindow_acquire(m_NativeWindow);

    const EGLint egl_attributes[] = {
        EGL_BLUE_SIZE, 8,
        EGL_GREEN_SIZE, 8, 
        EGL_RED_SIZE, 8,
        EGL_ALPHA_SIZE, 8,
        EGL_DEPTH_SIZE, 24,
        EGL_RENDERABLE_TYPE, 0x40,
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_NONE
    };

    m_EGLDisplay = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    eglInitialize(m_EGLDisplay, nullptr, nullptr);
    EGLint num_configs = 0;
    eglChooseConfig(m_EGLDisplay, egl_attributes, nullptr, 0, &num_configs);
    EGLConfig egl_config;
    eglChooseConfig(m_EGLDisplay, egl_attributes, &egl_config, 1, &num_configs);
    EGLint egl_format;
    eglGetConfigAttrib(m_EGLDisplay, egl_config, EGL_NATIVE_VISUAL_ID, &egl_format);
    ANativeWindow_setBuffersGeometry(m_NativeWindow, 0, 0, egl_format);

    const EGLint egl_context_attributes[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
    m_EGLContext = eglCreateContext(m_EGLDisplay, egl_config, EGL_NO_CONTEXT,
                                    egl_context_attributes);
    m_EGLSurface = eglCreateWindowSurface(m_EGLDisplay, egl_config, m_NativeWindow, nullptr);
    eglMakeCurrent(m_EGLDisplay, m_EGLSurface, m_EGLSurface, m_EGLContext);
    glClearColor(0.0, 0.0, 0.0, 0.0);

    IMGUI_CHECKVERSION();
    m_ImGUIContext = ImGui::CreateContext();
    ImGuiIO &io = ImGui::GetIO();

    io.LogFilename = nullptr;
    io.IniFilename = nullptr;
    m_Scale = (float)m_GLWidth / 1640.0f;
    
    // Font Configuration
    ImFontConfig font_cfg;
    font_cfg.OversampleH = 2;
    font_cfg.OversampleV = 1;

    // Support for Latin, Latin Extended, and Cyrillic (for Russian)
    static const ImWchar cyrillic_ranges[] = {
        0x0020, 0x00FF, // Basic Latin + Latin Supplement
        0x0100, 0x017F, // Latin Extended-A
        0x0400, 0x045F, // Cyrillic
        0x0460, 0x052F, // Cyrillic Supplement
        0x2000, 0x206F, // General Punctuation
        0,
    };

    io.Fonts->AddFontFromMemoryTTF(
        Exo2_Regular_ttf,
        Exo2_Regular_ttf_len,
        m_Scale * 22.0f,
        &font_cfg,
        cyrillic_ranges
    );

    // Merge FontAwesome Icons
    ImFontConfig icons_config;
    icons_config.MergeMode = true;
    icons_config.PixelSnapH = true;

    static const ImWchar icons_ranges[] = {
        ICON_MIN_FA,
        ICON_MAX_FA,
        0
    };

    io.Fonts->AddFontFromMemoryTTF(
        fa_solid_900_ttf,
        fa_solid_900_ttf_len,
        m_Scale * 18.0f,
        &icons_config,
        icons_ranges
    );
    ImGuiStyle &style = ImGui::GetStyle();
    
    style.ScaleAllSizes(m_Scale * 2.0f);
    style.WindowRounding = 3.0f;
    style.Colors[ImGuiCol_TitleBg] = style.Colors[ImGuiCol_TitleBgActive];
    ImGui_ImplAndroid_Init(m_NativeWindow);
    ImGui_ImplOpenGL3_Init("#version 300 es");

    if(!Touch_Init(m_ScreenWidth, m_ScreenHeight, false)) {
        return false;
    }
    setTouchOrientation(m_DisplayInfo.orientation);

    return m_State = true;
}

void NazgGUI::UnInitialize() {
    if (m_ImGUIContext != nullptr)
    {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplAndroid_Shutdown();
        ImGui::DestroyContext(m_ImGUIContext);
    }

    if (m_EGLDisplay != EGL_NO_DISPLAY)
    {
        eglMakeCurrent(m_EGLDisplay, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);

        if (EGL_NO_CONTEXT != m_EGLContext)
            eglDestroyContext(m_EGLDisplay, m_EGLContext);
        if (EGL_NO_SURFACE != m_EGLSurface)
            eglDestroySurface(m_EGLDisplay, m_EGLSurface);

        eglTerminate(m_EGLDisplay);
    }

    if (m_NativeWindow != nullptr)
    {
        ANativeWindow_release(m_NativeWindow);
    }
    m_EGLContext = EGL_NO_CONTEXT;
    m_EGLSurface = EGL_NO_SURFACE;
    m_EGLDisplay = EGL_NO_DISPLAY;
    m_NativeWindow = nullptr;
    m_State = false;
}

void NazgGUI::BeginFrame() {
    if (!m_State)
        return;

    m_DisplayInfo = JavaFunc::getDisplayInfo(); //android::ANativeWindowCreator::GetDisplayInfo();
    if(m_Orientation != m_DisplayInfo.orientation) {
        m_ScreenWidth = m_DisplayInfo.width;
        m_ScreenHeight = m_DisplayInfo.height;
        m_Orientation = m_DisplayInfo.orientation;
        setTouchOrientation(m_DisplayInfo.orientation);
        setScreen(m_ScreenWidth, m_ScreenHeight);
    }

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplAndroid_NewFrame(m_ScreenWidth, m_ScreenHeight);
    ImGui::NewFrame();
}

void NazgGUI::EndFrame() {
    if (!m_State)
        return;

    ImGui::Render();

    glViewport(0, 0, (int)ImGui::GetIO().DisplaySize.x, (int)ImGui::GetIO().DisplaySize.y);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    eglSwapBuffers(m_EGLDisplay, m_EGLSurface);
}

