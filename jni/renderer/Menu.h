#ifndef NAZG_MOD_MENU_H
#define NAZG_MOD_MENU_H
#include <jni.h>
#include <unordered_map>
#include <cstdio>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <ctime>
#include <functional>
#include "fonts/IconsFontAwesome6.h"
#include "Jenv/JavaFunc.h"
#include "hack/RoomInfo.h"
#include "auth/AuthSession.h"
#include "mem/Backend.h"
#include "utils/ConfigManager.h"

// ============================================================================
//  UI / UX REFACTOR  (presentation layer only)
//  ---------------------------------------------------------------------------
//  * Theme        : one source of truth for colour / spacing / radius / touch
//  * Components   : DrawSectionHeader, DrawSubHeader, DrawCard, DrawDivider,
//                   DrawToggle, DrawToggleGrid, DrawSlider*, DrawNavItem,
//                   DrawStatusBadge, DrawHintRow
//  * Navigation   : 5 feature tabs in a segmented pill bar + a separated
//                   destructive Exit button guarded by a confirm dialog
//  * Header/Footer: always-visible context (mode, active count, page, REC)
//  Feature logic, preference keys, callbacks and public symbols are UNCHANGED.
//  No new fonts, no new textures, no per-frame allocations.
// ============================================================================
namespace Menu {
    static int page = 1;
    static bool p_showMenu = true;
    static bool s_positionAdjust = false;
    static int s_adjustWhich = 0; // 0 retri, 1 switch, 2 ling, 3 attack, 5 intel panel
    inline bool wantToExit = false;
    static bool g_isRecording = false;
    static pid_t g_recordingPid = 0;
    static int g_recordingBitrateMbps = 50;

    enum Lang {
        ENGLISH = 0,
        INDONESIAN,
        RUSSIAN
    };
    static int g_Lang = ENGLISH;
    static bool g_ShowFPS = false;
    static int fpsPosX = -1.0f;
    static int fpsPosY = 25.0f;
    static int g_ScrollbarSize = 25;

    inline const char* T(const char* en, const char* id, const char* ru) {
        switch (g_Lang) {
            case ENGLISH: return en;
            case INDONESIAN: return id;
            case RUSSIAN: return ru;
        }
        return en;
    }

    // ========================================================================
    //  DESIGN SYSTEM
    // ========================================================================
    namespace Theme {
        // ---------------- palette ----------------
        inline const ImVec4 BgWindow      = ImVec4(0.047f, 0.055f, 0.075f, 0.98f);
        inline const ImVec4 BgSecondary   = ImVec4(0.031f, 0.039f, 0.055f, 0.96f);
        inline const ImVec4 BgPanel       = ImVec4(0.071f, 0.086f, 0.114f, 0.55f);
        inline const ImVec4 BgRaised      = ImVec4(0.098f, 0.118f, 0.153f, 0.55f);
        inline const ImVec4 BgInput       = ImVec4(0.098f, 0.118f, 0.153f, 0.90f);
        inline const ImVec4 Border        = ImVec4(0.145f, 0.196f, 0.278f, 0.55f);
        inline const ImVec4 BorderStrong  = ImVec4(0.204f, 0.278f, 0.396f, 0.80f);
        inline const ImVec4 TextPrimary   = ImVec4(0.949f, 0.961f, 0.980f, 1.000f);
        inline const ImVec4 TextSecondary = ImVec4(0.549f, 0.596f, 0.686f, 1.000f);
        inline const ImVec4 TextMuted     = ImVec4(0.408f, 0.447f, 0.518f, 1.000f);
        inline const ImVec4 Accent        = ImVec4(0.290f, 0.560f, 0.890f, 1.000f);
        inline const ImVec4 AccentHover   = ImVec4(0.380f, 0.635f, 0.945f, 1.000f);
        inline const ImVec4 AccentActive  = ImVec4(0.451f, 0.700f, 1.000f, 1.000f);
        inline const ImVec4 AccentDim     = ImVec4(0.290f, 0.560f, 0.890f, 0.16f);
        inline const ImVec4 AccentText    = ImVec4(0.451f, 0.700f, 1.000f, 1.000f);
        inline const ImVec4 Success       = ImVec4(0.204f, 0.870f, 0.451f, 1.000f);
        inline const ImVec4 SuccessDim    = ImVec4(0.204f, 0.870f, 0.451f, 0.16f);
        inline const ImVec4 Warning       = ImVec4(1.000f, 0.651f, 0.000f, 1.000f);
        inline const ImVec4 Danger        = ImVec4(0.937f, 0.325f, 0.325f, 1.000f);
        inline const ImVec4 DangerDim     = ImVec4(0.937f, 0.325f, 0.325f, 0.14f);
        inline const ImVec4 Hover         = ImVec4(1.000f, 1.000f, 1.000f, 0.060f);
        inline const ImVec4 Pressed       = ImVec4(1.000f, 1.000f, 1.000f, 0.110f);
        inline const ImVec4 Transparent   = ImVec4(0.000f, 0.000f, 0.000f, 0.000f);

        // ---------------- spacing (pre-scale) ----------------
        constexpr float ItemSpacingX = 10.0f;
        constexpr float ItemSpacingY = 8.0f;
        constexpr float FramePadX    = 12.0f;
        constexpr float FramePadY    = 8.0f;
        constexpr float WindowPad    = 12.0f;
        constexpr float SectionGap   = 10.0f;
        constexpr float TabGap       = 6.0f;
        constexpr float RowGap       = 6.0f;
        constexpr float CardPad      = 10.0f;
        constexpr float NestIndent   = 12.0f;

        // ---------------- corner radius ----------------
        constexpr float RadiusWindow = 14.0f;
        constexpr float RadiusPanel  = 10.0f;
        constexpr float RadiusButton = 8.0f;
        constexpr float RadiusInput  = 8.0f;
        constexpr float RadiusPill   = 9.0f;
        constexpr float RadiusCheck  = 4.0f;

        // ---------------- touch metrics ----------------
        constexpr float NavHeight    = 46.0f;   // >= 44dp touch target
        constexpr float RowHeight    = 38.0f;   // finger friendly row
        constexpr float HeaderH      = 38.0f;
        constexpr float FooterH      = 26.0f;
        constexpr float ExitWidth    = 116.0f;
        constexpr float BadgeH       = 20.0f;
        constexpr float CheckSize    = 18.0f;
        constexpr float ButtonH      = 40.0f;
        constexpr float GridGap      = 8.0f;

        // ---------------- helpers ----------------
        inline float S(float v) { return v * g_NazgGUI.getScale(); }
        inline float AnimStep(float current, float target, float speed = 16.0f) {
            float dt = ImGui::GetIO().DeltaTime;
            if (dt <= 0.0f || dt > 0.25f) dt = 1.0f / 60.0f;
            float k = dt * speed;
            if (k > 1.0f) k = 1.0f;
            return current + (target - current) * k;
        }
    }

    inline ImU32 U32(const ImVec4& c) { return ImGui::GetColorU32(c); }

    inline ImVec4 LerpColor(const ImVec4& a, const ImVec4& b, float t) {
        if (t <= 0.0f) return a;
        if (t >= 1.0f) return b;
        return ImVec4(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t,
                      a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t);
    }

    // Width every row/control should use. Cards publish their inner width in
    // g_RowWidth, so rows stay inside the card padding without extra pushes.
    static float g_RowWidth = 0.0f;

    inline float RowWidth() {
        float avail = ImGui::GetContentRegionAvail().x;
        if (g_RowWidth > 0.0f && g_RowWidth < avail) return g_RowWidth;
        if (avail < 1.0f) return g_RowWidth > 1.0f ? g_RowWidth : 1.0f;
        return avail;
    }

    inline void PushNestIndent() {
        float v = Theme::S(Theme::NestIndent);
        ImGui::Indent(v);
        g_RowWidth = (g_RowWidth > 0.0f ? g_RowWidth : ImGui::GetContentRegionAvail().x) - v;
    }
    inline void PopNestIndent() {
        float v = Theme::S(Theme::NestIndent);
        g_RowWidth += v;
        ImGui::Unindent(v);
    }

    // ========================================================================
    //  Style / theme application
    // ========================================================================
    inline void ApplyPremiumTheme() {
        ImGuiStyle& style = ImGui::GetStyle();

        style.WindowPadding = ImVec2(Theme::WindowPad, Theme::WindowPad);
        style.WindowTitleAlign = ImVec2(0.5f, 0.5f);
        style.WindowRounding = Theme::RadiusWindow;
        style.ChildRounding = Theme::RadiusPanel;
        style.FrameRounding = Theme::RadiusInput;
        style.GrabRounding = Theme::RadiusInput;
        style.PopupRounding = Theme::RadiusPanel;
        style.ScrollbarRounding = Theme::RadiusPanel;
        style.TabRounding = Theme::RadiusButton;
        style.ItemSpacing = ImVec2(Theme::ItemSpacingX, Theme::ItemSpacingY);
        style.ItemInnerSpacing = ImVec2(10, 6);
        style.FramePadding = ImVec2(Theme::FramePadX, Theme::FramePadY);
        style.IndentSpacing = 12.0f;
        style.ColumnsMinSpacing = 24.0f;
        style.ScrollbarSize = Theme::S((float)(g_ScrollbarSize > 0 ? g_ScrollbarSize : 25));
        style.GrabMinSize = Theme::S(16.0f);

        style.Colors[ImGuiCol_WindowBg] = Theme::BgWindow;
        style.Colors[ImGuiCol_ChildBg] = Theme::BgSecondary;
        style.Colors[ImGuiCol_PopupBg] = ImVec4(0.039f, 0.047f, 0.067f, 0.98f);
        style.Colors[ImGuiCol_TitleBg] = Theme::BgSecondary;
        style.Colors[ImGuiCol_TitleBgActive] = Theme::BgSecondary;
        style.Colors[ImGuiCol_TitleBgCollapsed] = Theme::BgSecondary;
        style.Colors[ImGuiCol_Text] = Theme::TextPrimary;
        style.Colors[ImGuiCol_TextDisabled] = Theme::TextMuted;
        style.Colors[ImGuiCol_Border] = Theme::Border;
        style.Colors[ImGuiCol_Separator] = Theme::Border;

        style.Colors[ImGuiCol_FrameBg] = Theme::BgInput;
        style.Colors[ImGuiCol_FrameBgHovered] = Theme::BgRaised;
        style.Colors[ImGuiCol_FrameBgActive] = Theme::BgRaised;

        style.Colors[ImGuiCol_Button] = Theme::AccentDim;
        style.Colors[ImGuiCol_ButtonHovered] = Theme::AccentHover;
        style.Colors[ImGuiCol_ButtonActive] = Theme::AccentActive;

        style.Colors[ImGuiCol_CheckMark] = Theme::Accent;
        style.Colors[ImGuiCol_SliderGrab] = Theme::AccentActive;
        style.Colors[ImGuiCol_SliderGrabActive] = Theme::Accent;

        style.Colors[ImGuiCol_Header] = Theme::AccentDim;
        style.Colors[ImGuiCol_HeaderHovered] = Theme::AccentHover;
        style.Colors[ImGuiCol_HeaderActive] = Theme::AccentActive;

        style.Colors[ImGuiCol_Tab] = Theme::BgRaised;
        style.Colors[ImGuiCol_TabHovered] = Theme::AccentDim;
        style.Colors[ImGuiCol_TabActive] = Theme::Accent;
        style.Colors[ImGuiCol_TabUnfocused] = Theme::BgSecondary;
        style.Colors[ImGuiCol_TabUnfocusedActive] = Theme::BgRaised;

        style.Colors[ImGuiCol_ScrollbarBg] = Theme::BgSecondary;
        style.Colors[ImGuiCol_ScrollbarGrab] = Theme::BorderStrong;
        style.Colors[ImGuiCol_ScrollbarGrabHovered] = Theme::AccentHover;
        style.Colors[ImGuiCol_ScrollbarGrabActive] = Theme::AccentActive;
    }

    // Counts enabled features from the EXISTING state only (display helper).
    inline int ActiveFeatureCount() {
        int n = 0;
        if (Features::Minimap::enable) n++;
        if (Features::Minimap::monsters) n++;
        if (Features::ESP::esp_line || Features::ESP::esp_box || Features::ESP::esp_heroName ||
            Features::ESP::esp_cooldown || Features::ESP::esp_health || Features::ESP::esp_360_alert ||
            Features::ESP::esp_recall || Features::ESP::esp_self_visible ||
            Features::ESP::selena_trap_map || Features::ESP::selena_trap_minimap ||
            Features::ESP::selena_arrow_map || Features::ESP::selena_arrow_minimap ||
            Features::ESP::diggie_alarm_bomb_alert ||
            Features::ESP::moskov_ultimate_map || Features::ESP::moskov_ultimate_minimap ||
            Features::ESP::novaria_skill2_map || Features::ESP::novaria_skill2_minimap ||
            Features::ESP::esp_minions || Features::ESP::esp_creepName || Features::ESP::esp_creep_alert ||
            Features::ESP::esp_creepHealth || Features::ESP::esp_creepHPText) n++;
        if (Features::Skill::auto_retri) n++;
        if (Features::FOV::active) n++;
        return n;
    }

    static void StartScreenRecord() {
        int w = NazgGUI::Get().getScreenWidth();
        int h = NazgGUI::Get().getScreenHeight();
        char sizeArg[32];
        snprintf(sizeArg, sizeof(sizeArg), "%dx%d", w, h);
        char outPath[256];
        snprintf(outPath, sizeof(outPath), "/sdcard/mlbb_%ld.mp4", (long)time(nullptr));
        pid_t pid = fork();
        if (pid == 0) {
            setsid();
            char bitrateArg[16];
            snprintf(bitrateArg, sizeof(bitrateArg), "%d", g_recordingBitrateMbps * 1000000);
            execlp("screenrecord", "screenrecord", "--size", sizeArg, "--bit-rate", bitrateArg, outPath, nullptr);
            _exit(1);
        }
        if (pid > 0) {
            g_isRecording = true;
            g_recordingPid = pid;
        }
    }

    static void StopScreenRecord() {
        if (g_recordingPid > 0) {
            kill(g_recordingPid, SIGINT);
            waitpid(g_recordingPid, nullptr, WNOHANG);
            g_recordingPid = 0;
        } else {
            system("pkill -f screenrecord");
        }
        g_isRecording = false;
    }

    // ========================================================================
    //  REUSABLE UI COMPONENTS
    // ========================================================================
    inline void DrawDivider() {
        float w = RowWidth();
        ImVec2 p = ImGui::GetCursorScreenPos();
        ImGui::Dummy(ImVec2(w, Theme::S(1.0f)));
        ImGui::GetWindowDrawList()->AddLine(p, ImVec2(p.x + w, p.y), U32(Theme::Border), 1.0f);
        ImGui::Dummy(ImVec2(0, Theme::S(3.0f)));
    }

    // Page title: accent bar + icon + title + hairline
    inline void DrawSectionHeader(const char* icon, const char* title, const ImVec4& accent = Theme::AccentText) {
        float w = RowWidth();
        ImVec2 p = ImGui::GetCursorScreenPos();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        float lh = ImGui::GetTextLineHeight();
        float barW = Theme::S(3.0f);
        dl->AddRectFilled(ImVec2(p.x, p.y + Theme::S(1.0f)), ImVec2(p.x + barW, p.y + lh + Theme::S(1.0f)),
                          U32(accent), barW * 0.5f);
        float x = p.x + barW + Theme::S(9.0f);
        if (icon && icon[0]) {
            dl->AddText(ImVec2(x, p.y), U32(accent), icon);
            x += ImGui::CalcTextSize(icon).x + Theme::S(7.0f);
        }
        dl->AddText(ImVec2(x, p.y), U32(accent), title);
        ImGui::Dummy(ImVec2(w, lh + Theme::S(2.0f)));
        DrawDivider();
    }

    // Section sub-title inside a page (secondary typography level)
    inline void DrawSubHeader(const char* title, const ImVec4& accent = Theme::AccentText) {
        float y = ImGui::GetCursorPosY();
        if (y > Theme::S(2.0f)) ImGui::Dummy(ImVec2(0, Theme::S(Theme::SectionGap)));
        ImGui::Dummy(ImVec2(0, Theme::S(2.0f)));
        ImGui::PushStyleColor(ImGuiCol_Text, accent);
        ImGui::TextUnformatted(title);
        ImGui::PopStyleColor();
        ImGui::Dummy(ImVec2(0, Theme::S(2.0f)));
    }

    inline void DrawHintRow(const char* label, const char* value) {
        float w = RowWidth();
        ImGui::PushStyleColor(ImGuiCol_Text, Theme::TextMuted);
        ImGui::TextUnformatted(label);
        ImGui::PopStyleColor();
        ImGui::SameLine(0, Theme::S(8.0f));
        float used = ImGui::CalcTextSize(label).x + Theme::S(8.0f);
        ImVec2 p = ImGui::GetCursorScreenPos();
        if (p.x < ImGui::GetWindowPos().x) { /* keep layout sane */ }
        ImGui::PushStyleColor(ImGuiCol_Text, Theme::TextSecondary);
        ImGui::TextUnformatted(value);
        ImGui::PopStyleColor();
        (void)w; (void)used;
    }

    // Status badge: text carries the state, colour only reinforces it.
    inline bool DrawStatusBadge(const char* text, bool on) {
        ImVec2 sz = ImGui::CalcTextSize(text);
        float w = sz.x + Theme::S(18.0f);
        float h = Theme::S(Theme::BadgeH);
        ImVec2 p = ImGui::GetCursorScreenPos();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(p, ImVec2(p.x + w, p.y + h), U32(on ? Theme::SuccessDim : Theme::BgRaised), h * 0.5f);
        dl->AddRect(p, ImVec2(p.x + w, p.y + h), U32(on ? Theme::Success : Theme::Border), h * 0.5f);
        dl->AddText(ImVec2(p.x + Theme::S(9.0f), p.y + (h - ImGui::GetTextLineHeight()) * 0.5f),
                    U32(on ? Theme::Success : Theme::TextMuted), text);
        ImGui::Dummy(ImVec2(w, h));
        return on;
    }

    // -------------------------- Cards --------------------------
    namespace Detail {
        struct CardFrame { float x0, y0, w, pad, prevRowW; };
        inline CardFrame g_CardStack[4];
        inline int g_CardDepth = 0;
    }

    inline void DrawCard(float padPre = Theme::CardPad) {
        float pad = Theme::S(padPre);
        ImVec2 p = ImGui::GetCursorScreenPos();
        float w = ImGui::GetContentRegionAvail().x;
        if (Detail::g_CardDepth < 4) {
            Detail::CardFrame& f = Detail::g_CardStack[Detail::g_CardDepth++];
            f.x0 = p.x; f.y0 = p.y; f.w = w; f.pad = pad; f.prevRowW = g_RowWidth;
        }
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->ChannelsSplit(2);
        dl->ChannelsSetCurrent(1);                 // content on the upper channel
        ImGui::Dummy(ImVec2(w, pad));              // inner top padding
        ImGui::Indent(pad);
        g_RowWidth = w - pad * 2.0f;
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(Theme::ItemSpacingX, Theme::RowGap));
    }

    inline void EndCard() {
        if (Detail::g_CardDepth <= 0) return;
        Detail::CardFrame f = Detail::g_CardStack[--Detail::g_CardDepth];
        ImGui::PopStyleVar();
        float yEnd = ImGui::GetCursorScreenPos().y + f.pad;
        ImGui::Unindent(f.pad);
        ImVec2 endPos = ImGui::GetCursorScreenPos();
        ImGui::SetCursorScreenPos(ImVec2(f.x0, endPos.y));
        ImGui::Dummy(ImVec2(f.w, f.pad));          // inner bottom padding
        g_RowWidth = f.prevRowW;
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->ChannelsSetCurrent(0);                 // background layer
        dl->AddRectFilled(ImVec2(f.x0, f.y0), ImVec2(f.x0 + f.w, yEnd), U32(Theme::BgPanel), Theme::RadiusPanel);
        dl->AddRect(ImVec2(f.x0, f.y0), ImVec2(f.x0 + f.w, yEnd), U32(Theme::Border), Theme::RadiusPanel, 0, 1.0f);
        dl->ChannelsMerge();
    }

    // -------------------------- Rows --------------------------
    // prefKey : persistence key, forwarded to the callback EXACTLY as before
    //           (translations can therefore never leak into preference keys)
    // label   : display text only
    inline bool DrawToggle(const char* prefKey, const char* label, bool* value,
                           const std::function<void(const char*, bool)>& onChange,
                           float explicitWidth = 0.0f) {
        float w = explicitWidth > 0.0f ? explicitWidth : RowWidth();
        const float rowH = Theme::S(Theme::RowHeight);
        ImGui::PushID(prefKey);
        ImVec2 p = ImGui::GetCursorScreenPos();
        bool prev = *value;
        bool clicked = ImGui::InvisibleButton("##row", ImVec2(w, rowH));   // whole row = touch target
        bool hovered = ImGui::IsItemHovered();
        bool held = ImGui::IsItemActive();
        if (clicked) *value = !*value;

        ImDrawList* dl = ImGui::GetWindowDrawList();
        ImU32 bg = held ? U32(Theme::Pressed) : (hovered ? U32(Theme::Hover) : U32(Theme::BgRaised));
        dl->AddRectFilled(p, ImVec2(p.x + w, p.y + rowH), bg, Theme::RadiusButton);
        if (*value)                                                            // accent spine: state readable at a glance
            dl->AddRectFilled(p, ImVec2(p.x + Theme::S(2.5f), p.y + rowH), U32(Theme::Accent), Theme::RadiusButton);

        float cy = p.y + rowH * 0.5f;
        float cs = Theme::S(Theme::CheckSize);
        ImVec2 c0(p.x + Theme::S(10.0f), cy - cs * 0.5f);
        ImVec2 c1(c0.x + cs, c0.y + cs);
        dl->AddRectFilled(c0, c1, *value ? U32(Theme::Accent) : U32(Theme::BgSecondary), Theme::RadiusCheck);
        dl->AddRect(c0, c1, *value ? U32(Theme::AccentHover) : U32(Theme::BorderStrong), Theme::RadiusCheck);
        if (*value) {
            dl->AddLine(ImVec2(c0.x + cs * 0.22f, c0.y + cs * 0.53f), ImVec2(c0.x + cs * 0.43f, c0.y + cs * 0.74f),
                        IM_COL32(255, 255, 255, 255), Theme::S(2.0f));
            dl->AddLine(ImVec2(c0.x + cs * 0.43f, c0.y + cs * 0.74f), ImVec2(c0.x + cs * 0.80f, c0.y + cs * 0.26f),
                        IM_COL32(255, 255, 255, 255), Theme::S(2.0f));
        }

        const char* badge = *value ? "ON" : "OFF";
        ImVec2 bs = ImGui::CalcTextSize(badge);
        float bw = bs.x + Theme::S(18.0f);
        float bh = Theme::S(Theme::BadgeH);
        ImVec2 b0(p.x + w - Theme::S(10.0f) - bw, cy - bh * 0.5f);
        ImVec2 b1(b0.x + bw, b0.y + bh);
        dl->AddRectFilled(b0, b1, *value ? U32(Theme::SuccessDim) : U32(Theme::BgSecondary), bh * 0.5f);
        dl->AddRect(b0, b1, *value ? U32(Theme::Success) : U32(Theme::Border), bh * 0.5f);
        dl->AddText(ImVec2(b0.x + Theme::S(9.0f), b0.y + (bh - ImGui::GetTextLineHeight()) * 0.5f),
                    *value ? U32(Theme::Success) : U32(Theme::TextMuted), badge);

        float tx = c1.x + Theme::S(10.0f);
        float ty = cy - ImGui::GetTextLineHeight() * 0.5f;
        dl->PushClipRect(ImVec2(tx, p.y), ImVec2(b0.x - Theme::S(6.0f), p.y + rowH), true);
        dl->AddText(ImVec2(tx, ty), U32(Theme::TextPrimary), label);
        dl->PopClipRect();

        bool changed = (*value != prev);
        if (changed && onChange) onChange(prefKey, *value);
        ImGui::PopID();
        return changed;
    }

    // Convenience: persists under prefKey (same keys as before the refactor)
    inline bool DrawToggle(const char* prefKey, const char* label, bool* value) {
        return DrawToggle(prefKey, label, value, [](const char* k, bool v) { g_Preferences.set(k, v); }, 0.0f);
    }

    // 1..N column grid of toggles (replaces the old unstructured checkbox dumps)
    inline void DrawToggleGrid(const char* const* keys, const char* const* labels,
                               bool* const* ptrs, int count, int cols = 2,
                               const std::function<void(const char*, bool)>& onChange =
                                   [](const char* k, bool v) { g_Preferences.set(k, v); }) {
        if (cols < 1) cols = 1;
        float gap = Theme::S(Theme::GridGap);
        float cw = (RowWidth() - gap * (cols - 1)) / (float)cols;
        float x0 = ImGui::GetCursorScreenPos().x;
        for (int i = 0; i < count; i++) {
            if (i > 0) {
                if (i % cols == 0) ImGui::SetCursorScreenPos(ImVec2(x0, ImGui::GetCursorScreenPos().y));
                else ImGui::SameLine(0, gap);
            }
            DrawToggle(keys[i], labels[i], ptrs[i], onChange, cw);
        }
    }

    inline bool DrawSliderInt(const char* label, int* v, int lo, int hi, const char* fmt = "%d") {
        ImGui::PushID(label);
        float w = RowWidth();
        float x0 = ImGui::GetCursorScreenPos().x;
        float labelW = w * 0.42f;                    // fixed label column: every bar starts + ends aligned
        float ctrlX = x0 + labelW + Theme::S(12.0f);
        float ctrlW = x0 + w - ctrlX;
        ImGui::AlignTextToFramePadding();
        ImDrawList* sdl = ImGui::GetWindowDrawList();
        ImVec2 lp = ImGui::GetCursorScreenPos();
        sdl->PushClipRect(lp, ImVec2(x0 + labelW, lp.y + ImGui::GetTextLineHeight() + Theme::S(4.0f)), true);
        ImGui::TextUnformatted(label);
        sdl->PopClipRect();
        ImGui::SetCursorScreenPos(ImVec2(ctrlX, lp.y));
        ImGui::SetNextItemWidth(ctrlW > 1.0f ? ctrlW : 1.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, Theme::RadiusInput);
        bool changed = ImGui::SliderInt("##v", v, lo, hi, fmt);
        ImGui::PopStyleVar();
        ImGui::PopID();
        return changed;
    }

    inline bool DrawSliderFloat(const char* label, float* v, float lo, float hi, const char* fmt = "%.1f") {
        ImGui::PushID(label);
        float w = RowWidth();
        float x0 = ImGui::GetCursorScreenPos().x;
        float labelW = w * 0.42f;                    // fixed label column: every bar starts + ends aligned
        float ctrlX = x0 + labelW + Theme::S(12.0f);
        float ctrlW = x0 + w - ctrlX;
        ImGui::AlignTextToFramePadding();
        ImDrawList* sdl = ImGui::GetWindowDrawList();
        ImVec2 lp = ImGui::GetCursorScreenPos();
        sdl->PushClipRect(lp, ImVec2(x0 + labelW, lp.y + ImGui::GetTextLineHeight() + Theme::S(4.0f)), true);
        ImGui::TextUnformatted(label);
        sdl->PopClipRect();
        ImGui::SetCursorScreenPos(ImVec2(ctrlX, lp.y));
        ImGui::SetNextItemWidth(ctrlW > 1.0f ? ctrlW : 1.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, Theme::RadiusInput);
        bool changed = ImGui::SliderFloat("##v", v, lo, hi, fmt);
        ImGui::PopStyleVar();
        ImGui::PopID();
        return changed;
    }

    // Persisted slider: identical write semantics to the previous inline code.
    inline bool DrawPrefSliderInt(const char* prefKey, const char* label, int* v, int lo, int hi, const char* fmt = "%d") {
        ImGui::PushID(prefKey);
        bool changed = DrawSliderInt(label, v, lo, hi, fmt);
        ImGui::PopID();
        if (changed) { g_Preferences.set(prefKey, *v); return true; }
        return false;
    }
    inline bool DrawPrefSliderFloat(const char* prefKey, const char* label, float* v, float lo, float hi, const char* fmt = "%.1f") {
        ImGui::PushID(prefKey);
        bool changed = DrawSliderFloat(label, v, lo, hi, fmt);
        ImGui::PopID();
        if (changed) { g_Preferences.set(prefKey, *v); return true; }
        return false;
    }

    // -------------------------- Navigation --------------------------
    inline bool DrawNavItem(const char* icon, const char* label, float w, float h,
                            float t, bool active, bool destructive = false) {
        ImVec2 p = ImGui::GetCursorScreenPos();
        bool clicked = ImGui::InvisibleButton("##nav", ImVec2(w, h));
        bool hovered = ImGui::IsItemHovered();
        bool held = ImGui::IsItemActive();
        ImDrawList* dl = ImGui::GetWindowDrawList();

        ImVec4 hot = destructive ? Theme::Danger : Theme::Accent;
        ImVec4 bg = LerpColor(destructive ? Theme::DangerDim : Theme::BgRaised, hot, t);
        if (held) bg = LerpColor(bg, ImVec4(1.0f, 1.0f, 1.0f, bg.w), 0.22f);
        else if (hovered) bg = LerpColor(bg, ImVec4(1.0f, 1.0f, 1.0f, bg.w), 0.10f);
        dl->AddRectFilled(p, ImVec2(p.x + w, p.y + h), U32(bg), Theme::RadiusPill);
        dl->AddRect(p, ImVec2(p.x + w, p.y + h),
                    U32(LerpColor(Theme::Border, destructive ? Theme::Danger : Theme::AccentHover, t)),
                    Theme::RadiusPill, 0, 1.0f);

        ImVec4 fg = destructive
            ? (t > 0.5f ? ImVec4(1.0f, 1.0f, 1.0f, 1.0f) : Theme::Danger)
            : LerpColor(Theme::TextSecondary, ImVec4(1.0f, 1.0f, 1.0f, 1.0f), t);
        float iw = ImGui::CalcTextSize(icon).x;
        float tw = (label && label[0]) ? ImGui::CalcTextSize(label).x : 0.0f;
        float lh = ImGui::GetTextLineHeight();
        float oneLine = iw + (tw > 0.0f ? Theme::S(8.0f) + tw : 0.0f);
        float cx = p.x + w * 0.5f;

        if (oneLine <= w - Theme::S(12.0f)) {                       // icon + label on one line
            float x = cx - oneLine * 0.5f;
            float ty = p.y + (h - lh) * 0.5f;
            dl->AddText(ImVec2(x, ty), U32(fg), icon);
            if (tw > 0.0f) dl->AddText(ImVec2(x + iw + Theme::S(8.0f), ty), U32(fg), label);
        } else if (lh * 2.0f + Theme::S(4.0f) <= h) {                // stack icon over label
            float ty = p.y + (h - (lh * 2.0f + Theme::S(4.0f))) * 0.5f;
            dl->AddText(ImVec2(cx - iw * 0.5f, ty), U32(fg), icon);
            if (tw > 0.0f)
                dl->AddText(ImVec2(cx - tw * 0.5f, ty + lh + Theme::S(4.0f)), U32(fg), label);
        } else {                                                     // icon only
            dl->AddText(ImVec2(cx - iw * 0.5f, p.y + (h - lh) * 0.5f), U32(fg), icon);
        }

        if (t > 0.01f) {                                             // active underline (grows in)
            float uw = w * 0.34f * t;
            dl->AddRectFilled(ImVec2(cx - uw * 0.5f, p.y + h - Theme::S(2.5f)),
                              ImVec2(cx + uw * 0.5f, p.y + h),
                              U32(destructive ? Theme::Danger : Theme::AccentActive), 1.0f);
        }
        return clicked;
    }


    // ========================================================================
    //  PAGE: MINIMAP
    // ========================================================================
    inline void DrawMinimapPage() {
        //DrawSectionHeader(ICON_FA_MAP, T("Minimap", "Peta", "Миникарта"));

        DrawSubHeader(T("General", "Umum", "Основные"));
        DrawCard();
        // NOTE: "Enable" historically persisted under the key "Minimap Icon"
        DrawToggle("Minimap Icon", T("Enable", "Aktifkan", "Включить"), &Features::Minimap::enable,
                   [](const char*, bool v) { g_Preferences.set("Minimap Icon", v); });
        DrawToggle("Hide Border", "Hide Border", &Features::Minimap::hide_border);
        DrawToggle("Minimap Monsters", T("Monster Dots", "Titik Monster", "Точки монстров"), &Features::Minimap::monsters);
        DrawToggle("Minimap Minions Dot", T("Minions Dot", "Titik Minion", "Точки миньонов"), &Features::Minimap::minions_dot);
       // DrawToggle("Minimap Show IDs", T("Show IDs (Debug)", "Tampilkan ID (Debug)", "ID (дебаг)"), &Features::Minimap::show_ids);
        DrawToggle("Minimap Recall", T("Recall Alert", "Peringatan Recall", "Алерт возврата"), &Features::Minimap::recall,
                   [](const char*, bool v) { g_Preferences.set("Minimap Recall", v); });
        EndCard();

        DrawSubHeader(T("Customization", "Kustomisasi", "Настройки"));
        DrawCard();
        DrawPrefSliderInt("Minimap_size",        "Map Size",         &Features::Minimap::size,        0, 1000);
        DrawPrefSliderInt("Minimap_pos_x",       "Map X",            &Features::Minimap::pos_x,       0, 2000);
        DrawPrefSliderInt("Minimap_pos_y",       "Map Y",            &Features::Minimap::pos_y,       0, 2000);
        DrawPrefSliderInt("Minimap_icon_size",   "Icon Size",        &Features::Minimap::icon_size,   0, 100);
        DrawPrefSliderInt("Minimap_monster_dot", "Monster Dot Size", &Features::Minimap::monster_dot, 2, 30);
        DrawPrefSliderInt("Minimap_mon_x",       "Monster X",        &Features::Minimap::mon_x,   -100, 100);
        DrawPrefSliderInt("Minimap_mon_y",       "Monster Y",        &Features::Minimap::mon_y,   -100, 100);
        DrawPrefSliderInt("Minimap_resp_x",      "Respawn X",        &Features::Minimap::resp_x,  -100, 100);
        DrawPrefSliderInt("Minimap_resp_y",      "Respawn Y",        &Features::Minimap::resp_y,  -100, 100);
        {
            float its = Features::Minimap::id_text_size;
            if (DrawPrefSliderFloat("Minimap ID Text Size", "Entity ID Size", &its, 6.0f, 30.0f, "%.0f"))
                Features::Minimap::id_text_size = its;
        }
        EndCard();

        DrawCard();
        if (ImGui::CollapsingHeader("Monster Position", ImGuiTreeNodeFlags_None)) {
            DrawPrefSliderInt("MM_Serp_x", "Serpent X",   &Features::Minimap::serp_x, -100, 100);
            DrawPrefSliderInt("MM_Serp_y", "Serpent Y",   &Features::Minimap::serp_y, -100, 100);
            DrawPrefSliderInt("MM_Fiend_x", "Fiend X",    &Features::Minimap::fiend_x, -100, 100);
            DrawPrefSliderInt("MM_Fiend_y", "Fiend Y",    &Features::Minimap::fiend_y, -100, 100);
            DrawPrefSliderInt("MM_Rock_x", "Rockursa X",  &Features::Minimap::rock_x, -100, 100);
            DrawPrefSliderInt("MM_Rock_y", "Rockursa Y",  &Features::Minimap::rock_y, -100, 100);
            DrawPrefSliderInt("MM_Cram_x", "Crammer X",   &Features::Minimap::cram_x, -100, 100);
            DrawPrefSliderInt("MM_Cram_y", "Crammer Y",   &Features::Minimap::cram_y, -100, 100);
            DrawPrefSliderInt("MM_Liz_x", "Lizard X",     &Features::Minimap::liz_x, -100, 100);
            DrawPrefSliderInt("MM_Liz_y", "Lizard Y",     &Features::Minimap::liz_y, -100, 100);
            DrawPrefSliderInt("MM_Crab_x", "Crab X",      &Features::Minimap::crab_x, -100, 100);
            DrawPrefSliderInt("MM_Crab_y", "Crab Y",      &Features::Minimap::crab_y, -100, 100);
        }
        EndCard();

        DrawSubHeader(T("Respawn Filter", "Filter Respawn", "Фильтр респауна"), Theme::Warning);
        DrawCard();
        {
            static const char* keys[9] = {
                "MM Respawn Lord", "MM Respawn Turtle", "MM Respawn Lithowanderer",
                "MM Respawn Fiend", "MM Respawn Serpent", "MM Respawn Crab",
                "MM Respawn Rockursa", "MM Respawn Lizard", "MM Respawn Crammer"
            };
            static const char* labels[9] = {
                "Lord", "Turtle", "Lithowanderer",
                "Fiend (Red Buff)", "Serpent (Blue Buff)", "Crab",
                "Rockursa", "Lizard", "Crammer"
            };
            bool* ptrs[9] = {
                &Features::Minimap::resp_lord, &Features::Minimap::resp_turtle, &Features::Minimap::resp_lithowanderer,
                &Features::Minimap::resp_fiend, &Features::Minimap::resp_serpent, &Features::Minimap::resp_crab,
                &Features::Minimap::resp_rockursa, &Features::Minimap::resp_lizard, &Features::Minimap::resp_crammer
            };
            DrawToggleGrid(keys, labels, ptrs, 9, 3);
        }
        EndCard();
    }

    // ========================================================================
    //  PAGE: ESP
    // ========================================================================
    inline void DrawEspPage() {
        //DrawSectionHeader(ICON_FA_EYE, T("ESP", "ESP", "ESP"));

        DrawSubHeader(T("Heroes / Visual", "Pahlawan / Visual", "Герои / Визуал"));
        DrawCard();
        {
            static const char* keys[8] = {
                "ESP Line", "ESP Box", "ESP Hero Name", "ESP Cooldown", "ESP Health", "ESP 360 Alert",
                "ESP Recall Alert", "ESP Self Visible"
            };
            static const char* labels[8] = {
                "ESP Line", "ESP Box", "Hero Name", "Cooldown", "Health Bar", "360 Alert",
                "Recall Alert", "Self Visible"
            };
            bool* ptrs[8] = {
                &Features::ESP::esp_line, &Features::ESP::esp_box, &Features::ESP::esp_heroName,
                &Features::ESP::esp_cooldown, &Features::ESP::esp_health, &Features::ESP::esp_360_alert,
                &Features::ESP::esp_recall, &Features::ESP::esp_self_visible
            };
            DrawToggleGrid(keys, labels, ptrs, 8, 2);
        }
        EndCard();

        DrawSubHeader(T("Selena", "Selena", "Селена"), Theme::Warning);
        DrawCard();
        {
            static const char* keys[4] = {
                "ESP Selena Trap Map", "ESP Selena Trap Minimap",
                "ESP Selena Arrow Map", "ESP Selena Arrow Minimap"
            };
            static const char* labels[4] = {
                "Trap Map Marker", "Trap Minimap Marker",
                "Arrow Map Marker", "Arrow Minimap Marker"
            };
            bool* ptrs[4] = {
                &Features::ESP::selena_trap_map, &Features::ESP::selena_trap_minimap,
                &Features::ESP::selena_arrow_map, &Features::ESP::selena_arrow_minimap
            };
            DrawToggleGrid(keys, labels, ptrs, 4, 2);
        }
        EndCard();

        DrawSubHeader(T("Moskov", "Moskov", "Москов"), Theme::Warning);
        DrawCard();
        {
            static const char* keys[2] = { "ESP Moskov Ultimate Map", "ESP Moskov Ultimate Minimap" };
            static const char* labels[2] = { "Ultimate Map Marker", "Ultimate Minimap Marker" };
            bool* ptrs[2] = { &Features::ESP::moskov_ultimate_map, &Features::ESP::moskov_ultimate_minimap };
            DrawToggleGrid(keys, labels, ptrs, 2, 2);
        }
        EndCard();

        DrawSubHeader(T("Novaria", "Novaria", "Новариа"), Theme::Warning);
        DrawCard();
        {
            static const char* keys[2] = { "ESP Novaria Skill 2 Map", "ESP Novaria Skill 2 Minimap" };
            static const char* labels[2] = { "Skill 2 Map Marker", "Skill 2 Minimap Marker" };
            bool* ptrs[2] = { &Features::ESP::novaria_skill2_map, &Features::ESP::novaria_skill2_minimap };
            DrawToggleGrid(keys, labels, ptrs, 2, 2);
        }
        EndCard();

        DrawSubHeader(T("Diggie", "Diggie", "Дигги"), Theme::Warning);
        DrawCard();
        {
            static const char* keys[1] = { "ESP Diggie Alarm Bomb Alert" };
            static const char* labels[1] = { "Alarm Bomb Alert" };
            bool* ptrs[1] = { &Features::ESP::diggie_alarm_bomb_alert };
            DrawToggleGrid(keys, labels, ptrs, 1, 1);
        }
        EndCard();

        DrawSubHeader(T("Monsters / Creeps", "Monster / Creep", "Монстры / Крипы"), Theme::Warning);
        DrawCard();
        {
            static const char* keys[5] = {
                "ESP Minions", "ESP Creep Name", "ESP Turtle/Lord Alert", "ESP Creep HP",
                "ESP Creep HP Text"
            };
            static const char* labels[5] = {
                "Minions", "Creep Name", "Turtle/Lord Alert", "Creep HP",
                "Creep HP Text"
            };
            bool* ptrs[5] = {
                &Features::ESP::esp_minions, &Features::ESP::esp_creepName, &Features::ESP::esp_creep_alert,
                &Features::ESP::esp_creepHealth, &Features::ESP::esp_creepHPText
            };
            DrawToggleGrid(keys, labels, ptrs, 5, 2);
            {
                float cas = Features::ESP::creep_alert_size;
                if (DrawPrefSliderFloat("Turtle/Lord Alert Size", "Alert Size", &cas, 0.5f, 2.0f, "%.2fx"))
                    Features::ESP::creep_alert_size = cas;
            }
        }
        EndCard();

        DrawSubHeader(T("Esp Panel", "Esp Panel", "Esp Panel"), Theme::Warning);
        DrawCard();
        {
            DrawToggle("Item ESP", T("Enable", "Aktifkan", "Включить"), &Features::Item::enable);
            DrawToggle("Item Ult", T("Ultimate Tracking", "Lacak Ultimate", "Отслеживание ульты"), &Features::Item::ult);
            DrawToggle("Item Spell", T("Spell Tracking", "Lacak Spell", "Отслеживание заклинания"), &Features::Item::spell);
            {
                float iis = Features::Item::intel_icon_size;
                if (DrawPrefSliderFloat("Intel Icon Size", "Icon Size", &iis, 24.0f, 64.0f, "%.0f"))
                    Features::Item::intel_icon_size = iis;
            }
            if (Features::Item::enable) {
                DrawSubHeader(T("Panel Position", "Posisi Panel", "Позиция панели"));
                float ibw = RowWidth();
                ImGui::PushID("itempos");
                if (ImGui::Button(T("Adjust Position", "Atur Posisi", "Настроить позицию"), ImVec2(ibw, Theme::S(Theme::ButtonH)))) {
                    s_adjustWhich = 5;
                    s_positionAdjust = true;
                }
                ImGui::PopID();
            }
        }
        EndCard();
    }

    // ========================================================================
    //  PAGE: AUTO SKILL
    // ========================================================================
    inline void DrawAutoSkillPage() {
        //DrawSectionHeader(ICON_FA_BOLT, T("Auto Retribution", "Retribusi Otomatis", "Авто Ретри"));

        if (ImGui::CollapsingHeader(T("Auto Retribution", "Retribusi Otomatis", "Авто Ретри"), ImGuiTreeNodeFlags_None)) {
        DrawCard();
        DrawToggle("Auto Retri", T("Enable", "Aktifkan", "Включить"), &Features::Skill::auto_retri,
                   [](const char*, bool v) { g_Preferences.set("Auto Retri", v); });

        if (Features::Skill::auto_retri) {
            PushNestIndent();
            DrawToggle("Retri Near Enemy", "Enable near enemy", &Features::Skill::retri_near_enemy);

            if (Features::Skill::retri_near_enemy) {
                float dist = Features::Skill::retri_enemy_distance;
                if (DrawPrefSliderFloat("Retri Enemy Distance", "Enemy Distance", &dist, 5.0f, 20.0f, "%.1fm"))
                    Features::Skill::retri_enemy_distance = dist;
            }

            DrawToggle("Retri Switch", "Retri Switch", &Features::Skill::retri_switch);

            if (Features::Skill::retri_switch) {
                DrawSubHeader(T("Switch Position", "Posisi Switch", "Позиция свитча"));
                float mibw = RowWidth();
                ImGui::PushID("swpos");
                if (ImGui::Button(T("Adjust Position", "Atur Posisi", "Настроить позицию"), ImVec2(mibw, Theme::S(Theme::ButtonH)))) {
                    s_adjustWhich = 1;
                    s_positionAdjust = true;
                }
                ImGui::PopID();
            }

            DrawSubHeader(T("Button Position", "Posisi Tombol", "Позиция кнопки"));
            float bw = RowWidth();
            if (ImGui::Button(T("Adjust Position", "Atur Posisi", "Настроить позицию"), ImVec2(bw, Theme::S(Theme::ButtonH)))) {
                s_adjustWhich = 0;
                s_positionAdjust = true;
            }
            PopNestIndent();
        }
        EndCard();

        if (Features::Skill::auto_retri) {
            DrawSubHeader(T("UI Transparency", "Transparansi UI", "Прозрачность UI"));
            DrawCard();
            DrawPrefSliderInt("Retri Button Alpha", "Retri Button Alpha", &Features::Skill::btn_alpha, 0, 255);
            EndCard();
        }

        DrawSubHeader(T("Trigger Targets", "Target Pemicu", "Цели Триггера"), Theme::Warning);
        DrawCard();
        {
            static const char* keys[9] = {
                "Lord", "Turtle", "Lithowanderer",
                "Fiend(Red Buff)", "Serpent(Blue Buff)", "Crab",
                "Rockursa", "Lizard", "Crammer"
            };
            static const char* labels[9] = {
                "Lord", "Turtle", "Lithowanderer",
                "Fiend (Red Buff)", "Serpent (Blue Buff)", "Crab",
                "Rockursa", "Lizard", "Crammer"
            };
            bool* ptrs[9] = {
                &Features::Skill::trigger_lord, &Features::Skill::trigger_turtle, &Features::Skill::trigger_lithowanderer,
                &Features::Skill::trigger_fiend, &Features::Skill::trigger_serpent, &Features::Skill::trigger_crab,
                &Features::Skill::trigger_rockursa, &Features::Skill::trigger_lizard, &Features::Skill::trigger_crammer
            };
            DrawToggleGrid(keys, labels, ptrs, 9, 3);
        }
        EndCard();
        }

    }

    // ========================================================================
    //  PAGE: DRONE VIEW
    // ========================================================================
    inline void DrawDroneViewPage() {
        DrawSubHeader(T("Camera Zoom", "Zoom Kamera", "Зум"));
        DrawCard();
        if (DrawPrefSliderInt("DroneSlider", T("Zoom", "Zoom", "Зум"), &Features::FOV::target, 0, 30)) {
            Features::FOV::active = Features::FOV::target > 0;
        }
        EndCard();
    }

    // ========================================================================
    //  PAGE: ROOM INFO   (body preserved verbatim - data logic untouched)
    // ========================================================================
    inline void DrawRoomInfoPage() {
        //DrawSectionHeader(ICON_FA_USERS, T("Room Info", "Info Ruangan", "Комната"));
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(12, 12));
        ImGui::Indent(10.0f);
                if (g_showPlayerDetailInRoom) {
                    RefreshSelectedPlayer();
                    ImVec4 aS = ImVec4(0.45f, 0.70f, 1.0f, 1.0f);
                    ImVec4 tS = ImVec4(0.50f, 0.55f, 0.65f, 1.0f);

                    ImGui::Dummy(ImVec2(0, 4));
                    
                    // Profile section title
                    ImGui::PushStyleColor(ImGuiCol_Text, aS);
                    ImGui::Text("%s", T("Profile", "Profil", "Профиль"));
                    ImGui::PopStyleColor();
                    
                    // Dynamic right-alignment calculation for the back button
                    float btnWidth = 85.0f * g_NazgGUI.getScale();
                    ImGui::SameLine(ImGui::GetContentRegionAvail().x - btnWidth + 12.0f);
                    if (ImGui::Button(T(ICON_FA_ARROW_LEFT " Back", ICON_FA_ARROW_LEFT " Kembali", ICON_FA_ARROW_LEFT " Назад"), ImVec2(btnWidth, 0))) {
                        g_showPlayerDetailInRoom = false;
                    }
                    ImGui::Dummy(ImVec2(0, 6));

                    if (g_selectedPlayerIndex >= 0 && g_selectedPlayer.lUid() != 0) {
                        // Data Extraction Logic
                        struct RS { uint32_t r; uint32_t t; uint32_t w; float wr; } rs[5] = {};
                        uint32_t tm_count = 0, tw = 0, br = 0, bc = 0;
                        if (g_selectedPlayer.vCurSeasonRealRoadInfo()) {
                            List<uintptr_t> rl = activeBackend().read<List<uintptr_t>>(g_selectedPlayer.vCurSeasonRealRoadInfo());
                            if (rl.isValid() && rl.getSize() > 0) {
                                int sz = rl.getSize() > 5 ? 5 : rl.getSize();
                                for (int ei = 0; ei < sz; ei++) {
                                    uintptr_t op = rl.getItem(ei); if (!op) continue;
                                    PlayerRealRoadInfo_t inf = PlayerRealRoadInfo_t::Read(op);
                                    if (inf.iRealRoad() < 1 || inf.iRealRoad() > 5) continue;
                                    int idx = inf.iRealRoad() - 1; rs[idx] = {inf.iRealRoad(), inf.iTotalNum(), inf.iWinNum(), 0};
                                    rs[idx].wr = inf.iTotalNum() > 0 ? (float)inf.iWinNum() / inf.iTotalNum() * 100.0f : 0;
                                    tm_count += inf.iTotalNum(); tw += inf.iWinNum();
                                    if (inf.iTotalNum() > bc) { bc = inf.iTotalNum(); br = inf.iRealRoad(); }
                                }
                            }
                        }
                        float owr = tm_count > 0 ? (float)tw / tm_count * 100.0f : 0;
                        static int dbgProfF = 0;
                        if ((++dbgProfF % 120) == 0) {
                            LOGI("PROF dbg: uid=%llu road=%u matches=%u best=%u top=%d,%d,%d",
                                (unsigned long long)g_selectedPlayer.lUid(), g_selectedPlayer.iRoad(), tm_count, br,
                                selectedTopHeroCount > 0 ? selectedTopHeroes[0].heroId : -1,
                                selectedTopHeroCount > 1 ? selectedTopHeroes[1].heroId : -1,
                                selectedTopHeroCount > 2 ? selectedTopHeroes[2].heroId : -1);
                        }

                        // ============================================================
                        // FIXED: Unified Box Background Frame with Safe Bounding Inset
                        // ============================================================
                        ImGui::BeginGroup();
                        ImDrawList* box_draw = ImGui::GetWindowDrawList();
                        box_draw->ChannelsSplit(2);
                        box_draw->ChannelsSetCurrent(1); // Target foreground layer

                        ImGui::Dummy(ImVec2(0, 12.0f)); // Inner Top Padding

                        // Calculate precise column spacing to eliminate text edge overflow clipping
                        float totalAvailWidth = ImGui::GetContentRegionAvail().x;
                        float paddedTableWidth = totalAvailWidth - 28.0f; // Leaves uniform 14px padding on left & right edges
                        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 14.0f);

                        if (ImGui::BeginTable("UnifiedTopCardLayout", 2, ImGuiTableFlags_NoSavedSettings, ImVec2(paddedTableWidth, 0))) {
                            ImGui::TableSetupColumn("LeftProfile", ImGuiTableColumnFlags_WidthStretch, 1.0f);
                            ImGui::TableSetupColumn("RightStats", ImGuiTableColumnFlags_WidthStretch, 1.45f); // Expanded text width distribution ratio
                            
                            // --- COLUMN 1: Profile Info ---
                            ImGui::TableNextColumn();
                            ImGui::BeginGroup();
                            
                            ImGui::TextColored(aS, "%s", g_selectedPlayer.sName().GetCString().c_str());
                            ImGui::TextColored(tS, "UID: %llu", g_selectedPlayer.lUid());
                            ImGui::Dummy(ImVec2(0, 2));
                            
                            {
                                float oldY = ImGui::GetCursorPosY();
                                ImGui::Text("Rank: "); ImGui::SameLine(0, 4);
                                float iS = 20.0f * g_NazgGUI.getScale();
                                IconManagerInst.DrawRankImage(g_selectedPlayer.uiRankLevel(), iS);
                                ImGui::SameLine(0, 4);
                                ImGui::SetCursorPosY(oldY + (iS - ImGui::GetTextLineHeight()) * 0.5f);
                                int sN = GetStarNumber(g_selectedPlayer.uiRankLevel());
                                if (sN >= 0)
                                    ImGui::Text("%s %d", GetRankTier(g_selectedPlayer.uiRankLevel()), sN);
                                else
                                    ImGui::Text("%s", GetRankTier(g_selectedPlayer.uiRankLevel()));
                            }
                            
                            ImGui::Text("Role: %s", GetRoleName(g_selectedPlayer.iRoad()));
                            
                            ImGui::EndGroup();

                            // --- COLUMN 2: Season Stats ---
                            ImGui::TableNextColumn();
                            ImGui::BeginGroup();
                            
                            ImGui::TextColored(aS, T("Ranked Season Stats", "Stat Musim Ranked", "Статистика ранга"));
                            ImGui::Text("%u Matches | %u Wins (%.1f%%)", tm_count, tw, owr);
                            if (br != 0) {
                                ImGui::TextColored(tS, "Main: %s (%s) \xe2\x80\x94 %u matches", GetRoleName(br), GetAchievementTitle(br), bc);
                            } else {
                                ImGui::TextDisabled("Main: -");
                            }
                            
                            ImGui::EndGroup();

                            ImGui::EndTable();
                        }

                        // Reset internal coordinate pointer and baseline container widths
                        ImGui::SetCursorPosX(ImGui::GetCursorPosX() - 14.0f);
                        ImGui::Dummy(ImVec2(totalAvailWidth, 12.0f)); // Inner Bottom Padding + Background bounding size synchronization
                        ImGui::EndGroup();

                        // Render background box frame assets safely
                        ImVec2 boxMin = ImGui::GetItemRectMin();
                        ImVec2 boxMax = ImGui::GetItemRectMax();
                        box_draw->ChannelsSetCurrent(0); // Focus back buffer layer
                        box_draw->AddRectFilled(boxMin, boxMax, ImGui::GetColorU32(ImGuiCol_ChildBg), 10.0f);
                        box_draw->AddRect(boxMin, boxMax, ImGui::GetColorU32(ImGuiCol_Border), 10.0f);
                        box_draw->ChannelsMerge();

                        ImGui::Dummy(ImVec2(0, 10));

                        // ============================================================
                        // Role Performance Table
                        // ============================================================
                        ImGui::TextColored(aS, T("Role Performance", "Performa Peran", "Производительность роли"));
                        ImGui::Separator(); ImGui::Dummy(ImVec2(0, 6.0f));
                        {
                            float rA = ImGui::GetContentRegionAvail().x;
                            float rW = rA * 0.98f; float rM = (rA - rW) * 0.5f;
                            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + rM);
                            ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(8.0f, 10.0f));
                            ImGui::PushStyleColor(ImGuiCol_TableRowBg, ImVec4(0.29f, 0.56f, 0.89f, 0.08f));
                            ImGui::PushStyleColor(ImGuiCol_TableRowBgAlt, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
                            if (ImGui::BeginTable("RB", 4, ImGuiTableFlags_NoSavedSettings | ImGuiTableFlags_RowBg, ImVec2(rW, 0))) {
                                ImGui::TableSetupColumn("Role", ImGuiTableColumnFlags_WidthFixed, 75.0f * g_NazgGUI.getScale());
                                ImGui::TableSetupColumn("M", ImGuiTableColumnFlags_WidthFixed, 60.0f * g_NazgGUI.getScale());
                                ImGui::TableSetupColumn("W", ImGuiTableColumnFlags_WidthFixed, 60.0f * g_NazgGUI.getScale());
                                ImGui::TableSetupColumn("WR", ImGuiTableColumnFlags_WidthStretch);
                                ImGui::TableHeadersRow();
                                for (int ri = 0; ri < 5; ri++) {
                                    uint32_t roleId = ri + 1;
                                    bool isCurrent = (roleId == g_selectedPlayer.iRoad());
                                    bool hasData = (rs[ri].r != 0);
                                    if (!isCurrent && !hasData) continue;
                                    ImGui::TableNextRow();
                                    ImGui::AlignTextToFramePadding();
                                    ImGui::TableNextColumn();
                                    if (isCurrent)
                                        ImGui::TextColored(aS, "%s %s", ICON_FA_CARET_RIGHT, GetRoleName(roleId));
                                    else if (rs[ri].r == br)
                                        ImGui::TextColored(ImVec4(1.0f, 0.85f, 0.3f, 1.0f), "%s", GetRoleName(roleId));
                                    else
                                        ImGui::Text("%s", GetRoleName(roleId));
                                    ImGui::TableNextColumn();
                                    if (hasData) ImGui::Text("%u", rs[ri].t); else ImGui::Text("-");
                                    ImGui::TableNextColumn();
                                    if (hasData) ImGui::TextColored(tS, "%u", rs[ri].w); else ImGui::Text("-");
                                    ImGui::TableNextColumn();
                                    if (hasData) {
                                        float wrv = rs[ri].wr;
                                        ImVec4 wc = wrv >= 55.0f ? ImVec4(0.2f,0.9f,0.3f,1.0f) : (wrv >= 50.0f ? ImVec4(1.0f,0.85f,0.2f,1.0f) : ImVec4(1.0f,0.3f,0.3f,1.0f));
                                        float bf = wrv / 100.0f; if (bf > 1.0f) bf = 1.0f;
                                        ImGui::TextColored(wc, "%.1f%%", wrv); ImGui::SameLine(0, 6);
                                        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 6.0f);
                                        ImGui::PushStyleColor(ImGuiCol_PlotHistogram, wc);
                                        ImGui::ProgressBar(bf, ImVec2(80.0f * g_NazgGUI.getScale(), 14.0f * g_NazgGUI.getScale()), "");
                                        ImGui::PopStyleColor();
                                        ImGui::PopStyleVar();
                                    } else {
                                        ImGui::TextDisabled("-");
                                    }
                                }
                                ImGui::EndTable();
                            }
                            ImGui::PopStyleColor(2); ImGui::PopStyleVar();
                        }
                        ImGui::Dummy(ImVec2(0, 8));

                        // ============================================================
                        // Season Heroes Section
                        // ============================================================
                        ImGui::TextColored(aS, T("Ranked Season Heroes", "Hero Musim Ranked", "Герои ранга"));
                        ImGui::Separator(); ImGui::Dummy(ImVec2(0, 4.0f));
                        {
                            float pW = ImGui::GetContentRegionAvail().x;

                            // Left Panel: Top 10
                            ImGui::BeginGroup();
                                ImGui::TextColored(aS, T("Top 10", "10 Teratas", "Топ 10"));
                            ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 6.0f);
                            ImGui::BeginChild("T10", ImVec2(pW * 0.54f, 240.0f * g_NazgGUI.getScale()), true, ImGuiWindowFlags_NoScrollbar);
                            ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(8.0f, 4.0f));
                            ImGui::PushStyleColor(ImGuiCol_TableRowBg, ImVec4(0.29f, 0.56f, 0.89f, 0.06f));
                            ImGui::PushStyleColor(ImGuiCol_TableRowBgAlt, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
                            if (ImGui::BeginTable("T10T", 2, ImGuiTableFlags_NoSavedSettings | ImGuiTableFlags_RowBg, ImVec2(0, 0))) {
                                ImGui::TableSetupColumn("Hero", ImGuiTableColumnFlags_WidthStretch);
                                ImGui::TableSetupColumn("M", ImGuiTableColumnFlags_WidthFixed, 50.0f * g_NazgGUI.getScale());
                                int cnt = selectedTopHeroCount > 10 ? 10 : selectedTopHeroCount;
                                for (int i = 0; i < cnt; i++) {
                                    ImGui::TableNextRow(); ImGui::TableNextColumn();
                                    float iS = 22.0f * g_NazgGUI.getScale(); float sY = ImGui::GetCursorPosY();
                                    IconManagerInst.DrawHeroImage(selectedTopHeroes[i].heroId, iS);
                                    ImGui::SameLine(0, 8);
                                    ImGui::SetCursorPosY(sY + (iS - ImGui::GetTextLineHeight()) * 0.5f);
                                    ImGui::Text("%s", GetHeroNameById(selectedTopHeroes[i].heroId));
                                    ImGui::TableNextColumn();
                                    ImGui::SetCursorPosY(sY + (iS - ImGui::GetTextLineHeight()) * 0.5f);
                                    ImGui::TextColored(tS, "%u", selectedTopHeroes[i].count);
                                }
                                ImGui::EndTable();
                            }
                            ImGui::PopStyleColor(2); ImGui::PopStyleVar(); ImGui::EndChild(); ImGui::PopStyleVar();
                            ImGui::EndGroup();

                            ImGui::SameLine(0, 10);

                            // Right Panel: Predicted Picks (all dict entries, filtered by role + flex)
                            ImGui::BeginGroup();
                            const char* rN = GetRoleName(g_selectedPlayer.iRoad());
                            char pL[64];
                            snprintf(pL, sizeof(pL), T("Predicted for %s", "Prediksi %s", "Прогноз %s"), rN);
                            ImGui::TextColored(aS, "%s", pL);
                            ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 6.0f);
                            ImGui::BeginChild("PL", ImVec2(pW * 0.44f, 240.0f * g_NazgGUI.getScale()), true, ImGuiWindowFlags_NoScrollbar);
                            ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(8.0f, 4.0f));
                            ImGui::PushStyleColor(ImGuiCol_TableRowBg, ImVec4(0.29f, 0.56f, 0.89f, 0.06f));
                            ImGui::PushStyleColor(ImGuiCol_TableRowBgAlt, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
                            if (ImGui::BeginTable("PT", 2, ImGuiTableFlags_NoSavedSettings | ImGuiTableFlags_RowBg, ImVec2(0, 0))) {
                                ImGui::TableSetupColumn("Hero", ImGuiTableColumnFlags_WidthStretch);
                                ImGui::TableSetupColumn("Rate", ImGuiTableColumnFlags_WidthFixed, 65.0f * g_NazgGUI.getScale());
                                int shown = 0;
                                uint32_t roleTotal = 0;
                                HeroCountPair roleHeroes[128] = {};
                                int roleCount = 0;
                                if (g_selectedPlayer.mapHeroBattleNum()) {
                                    auto dict = activeBackend().read<Dictionary<uint32_t, uint32_t>>(g_selectedPlayer.mapHeroBattleNum());
                                    if (dict.isValid() && dict.getCount() > 0) {
                                        int dictCount = dict.getCount();
                                        int readCount = dictCount > 128 ? 128 : dictCount;
                                        Dictionary<uint32_t, uint32_t>::Entry entries[128];
                                        activeBackend().read(dict.entries + 0x20, entries, sizeof(Dictionary<uint32_t, uint32_t>::Entry) * readCount);
                                        for (int i = 0; i < readCount; i++) {
                                            if (entries[i].hashCode > 0 && entries[i].value > 0) {
                                                if (CanHeroPlayRole(entries[i].key, g_selectedPlayer.iRoad())) {
                                                    roleHeroes[roleCount++] = { (int)entries[i].key, entries[i].value };
                                                    roleTotal += entries[i].value;
                                                }
                                            }
                                        }
                                    }
                                }
                                for (int i = 0; i < roleCount - 1; i++) {
                                    for (int j = i + 1; j < roleCount; j++) {
                                        if (roleHeroes[j].count > roleHeroes[i].count) {
                                            HeroCountPair tmp = roleHeroes[i];
                                            roleHeroes[i] = roleHeroes[j];
                                            roleHeroes[j] = tmp;
                                        }
                                    }
                                }
                                int displayCount = roleCount > 10 ? 10 : roleCount;
                                for (int i = 0; i < displayCount; i++) {
                                    ImGui::TableNextRow(); ImGui::TableNextColumn();
                                    float iS = 22.0f * g_NazgGUI.getScale(); float sY = ImGui::GetCursorPosY();
                                    IconManagerInst.DrawHeroImage(roleHeroes[i].heroId, iS);
                                    ImGui::SameLine(0, 8);
                                    ImGui::SetCursorPosY(sY + (iS - ImGui::GetTextLineHeight()) * 0.5f);
                                    ImGui::Text("%s", GetHeroNameById(roleHeroes[i].heroId));
                                    ImGui::TableNextColumn();
                                    ImGui::SetCursorPosY(sY + (iS - ImGui::GetTextLineHeight()) * 0.5f);
                                    ImGui::TextColored(tS, "%.1f%%", roleTotal > 0 ? (float)roleHeroes[i].count / roleTotal * 100.0f : 0);
                                    shown++;
                                }
                                if (shown == 0) {
                                    ImGui::TableNextRow(); ImGui::TableNextColumn();
                                    ImGui::TextDisabled(T("(no %s heroes)", "(tidak ada hero %s)", "(нет %s героев)"), rN);
                                    ImGui::TableNextColumn();
                                }
                                ImGui::EndTable();
                            }
                            ImGui::PopStyleColor(2); ImGui::PopStyleVar(); ImGui::EndChild(); ImGui::PopStyleVar();
                            ImGui::EndGroup();
                        }
                    }
                } else {
                    myCamp = -1;
                    DraftPrediction();
                    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.30f, 0.30f, 1.0f));
                    ImGui::Text(T("Enemy Info", "Info Musuh", "Враги"));
                    ImGui::PopStyleColor();
                    ImGui::Separator();
                    RoomInfo(false);

                    ImGui::Dummy(ImVec2(0, 14));
                    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.30f, 0.70f, 1.0f, 1.0f));
                    ImGui::Text(T("Team Info", "Info Tim", "Команда"));
                    ImGui::PopStyleColor();
                    ImGui::Separator();
                    RoomInfo(true);
                }

                // Cleanly close page-level layout variables
                ImGui::Unindent(10.0f);
                ImGui::PopStyleVar();
            }

    // ========================================================================
    //  PAGE: SETTINGS
    // ========================================================================
    // Re-read UI-level prefs (language, FPS, overlay pos). Called once at
    // first draw and after every config profile load/switch.
    inline void ReloadUiPrefs() {
        g_Lang = g_Preferences.get<int>("Language");
        g_ShowFPS = g_Preferences.get<bool>("Show FPS");
        fpsPosX = g_Preferences.get<int>("FPS Pos X");
        fpsPosY = g_Preferences.get<int>("FPS Pos Y");
        g_ScrollbarSize = g_Preferences.get<int>("Scrollbar Size");
        if (g_ScrollbarSize <= 0) g_ScrollbarSize = 25;
    }

    // Push a loaded config profile into every live consumer.
    inline void ApplyConfigLoaded() {
        Features::Load();
        ReloadUiPrefs();
    }

    // ========================================================================
    //  SETTINGS: CONFIG MANAGEMENT
    // ========================================================================
    inline void DrawConfigSection() {
        static std::string s_selected;
        static bool s_dirty = false;
        static int s_tick = 0;
        static std::string s_lastActive;
        static std::string s_notice;
        static bool s_noticeOk = true;

        const std::string active = ConfigManager::Active();
        if (s_selected.empty() || s_lastActive != active) {
            s_selected = active;
            s_lastActive = active;
            s_dirty = ConfigManager::IsDirty();
        }
        if ((++s_tick % 30) == 0) s_dirty = ConfigManager::IsDirty();

        DrawSubHeader(T("Config Management", "Manajemen Config", "Конфиги"));
        DrawCard();

        // Status row: active profile + state badge.
        {
            bool isDefault = (active == "Vascal_Config.json");
            std::string title = active.empty() ? "-" : active + (isDefault ? "  (default)" : "");
            ImGui::AlignTextToFramePadding();
            ImGui::PushStyleColor(ImGuiCol_Text, Theme::TextSecondary);
            ImGui::TextUnformatted(T("Config", "Config", "Конфиг"));
            ImGui::PopStyleColor();
            ImGui::SameLine(0, Theme::S(8.0f));
            ImGui::TextUnformatted(title.c_str());
            const char* badge = s_dirty ? T("Unsaved Config Changes", "Perubahan Belum Disimpan", "Несохранённые изменения")
                                        : T("Saved", "Tersimpan", "Сохранено");
            float bw = ImGui::CalcTextSize(badge).x + Theme::S(18.0f);
            (void)bw;
            ImGui::SameLine(0, Theme::S(8.0f));
            ImVec4 bc = s_dirty ? Theme::Warning : Theme::Success;
            ImGui::PushStyleColor(ImGuiCol_Text, bc);
            ImGui::TextUnformatted(badge);
            ImGui::PopStyleColor();
        }

        // Profile list.
        {
            std::vector<std::string> names = ConfigManager::List();
            ImGui::BeginChild("CfgList", ImVec2(RowWidth(), Theme::S(120.0f)), true);
            for (const std::string& n : names) {
                bool sel = (n == s_selected);
                if (ImGui::Selectable(n.c_str(), sel))
                    s_selected = n;
            }
            ImGui::EndChild();
        }

        // Load / Save.
        {
            float gap = Theme::S(8.0f);
            float bw = (RowWidth() - gap) * 0.5f;
            float bh = Theme::S(Theme::ButtonH);
            bool canLoad = !s_selected.empty() && (s_selected != active || s_dirty);
            if (!canLoad) ImGui::BeginDisabled();
            if (ImGui::Button(T("Load Selected", "Muat Pilihan", "Загрузить"), ImVec2(bw, bh))) {
                if (ConfigManager::Load(s_selected, [] { ApplyConfigLoaded(); })) {
                    s_notice.clear();
                } else {
                    s_notice = T("Load failed.", "Gagal memuat.", "Ошибка загрузки.");
                    s_noticeOk = false;
                }
                s_lastActive = ConfigManager::Active();
                s_selected = s_lastActive;
                s_dirty = ConfigManager::IsDirty();
            }
            if (!canLoad) ImGui::EndDisabled();
            ImGui::SameLine(0, gap);
            ImGui::BeginDisabled(!s_dirty);
            ImGui::PushStyleColor(ImGuiCol_Button, s_dirty ? Theme::AccentDim : Theme::BgRaised);
            if (ImGui::Button(T("Save Config Changes", "Simpan Perubahan", "Сохранить"), ImVec2(bw, bh))) {
                if (ConfigManager::Save()) {
                    s_notice.clear();
                } else {
                    s_notice = T("Save failed.", "Gagal menyimpan.", "Ошибка сохранения.");
                    s_noticeOk = false;
                }
                s_dirty = ConfigManager::IsDirty();
            }
            ImGui::PopStyleColor();
            ImGui::EndDisabled();
        }

        ImGui::Dummy(ImVec2(0, Theme::S(4.0f)));

        // New config: auto-numbered Vascal_Config_NNN.json, fresh and empty —
        // never copied from the default or the live store.
        {
            float bh = Theme::S(Theme::ButtonH);
            if (ImGui::Button(T("Create Config", "Buat Config", "Новый конфиг"), ImVec2(RowWidth(), bh))) {
                std::string autoName = ConfigManager::NextAutoName();
                if (!autoName.empty() && ConfigManager::Create(autoName, [] { ApplyConfigLoaded(); })) {
                    s_notice = T("Created: ", "Dibuat: ", "Создан: ") + autoName;
                    s_noticeOk = true;
                } else {
                    s_notice = T("Create failed.", "Gagal membuat.", "Ошибка создания.");
                    s_noticeOk = false;
                }
                s_lastActive = ConfigManager::Active();
                s_selected = s_lastActive;
                s_dirty = ConfigManager::IsDirty();
            }
        }

        if (!s_notice.empty()) {
            ImGui::PushStyleColor(ImGuiCol_Text, s_noticeOk ? Theme::Success : Theme::Danger);
            ImGui::TextUnformatted(s_notice.c_str());
            ImGui::PopStyleColor();
        }

        // Factory reset for the SELECTED profile, Vascal-owned only.
        // Applies live when the selected profile is the active one.
        if (s_selected.rfind("Vascal_Config", 0) == 0) {
            ImGui::Dummy(ImVec2(0, Theme::S(4.0f)));
            ImGui::PushStyleColor(ImGuiCol_Button, Theme::DangerDim);
            ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, Theme::RadiusButton);
            if (ImGui::Button(T("Reset Selected Config", "Reset Config Pilihan", "Сбросить выбранный"),
                              ImVec2(RowWidth(), Theme::S(Theme::ButtonH)))) {
                if (ConfigManager::ResetProfile(s_selected, [] { ApplyConfigLoaded(); })) {
                    s_notice = T("Selected config reset to defaults.", "Config pilihan dikembalikan.", "Выбранный конфиг сброшен.");
                    s_noticeOk = true;
                } else {
                    s_notice = T("Reset failed.", "Gagal mereset.", "Ошибка сброса.");
                    s_noticeOk = false;
                }
                s_dirty = ConfigManager::IsDirty();
            }
            ImGui::PopStyleColor();
            ImGui::PopStyleVar();
        }
        EndCard();
    }

    inline void DrawSettingsPage() {
        DrawConfigSection();

        DrawSubHeader(T("General", "Umum", "Основные"));
        DrawCard();
        {
            static const char* languages[] = { "English", "Bahasa Indonesia", "Русский" };
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(T("Language", "Bahasa", "Язык"));
            float w = RowWidth();
            float ctrlW = w - ImGui::CalcTextSize(T("Language", "Bahasa", "Язык")).x - Theme::S(12.0f);
            if (ctrlW >= Theme::S(140.0f)) {
                ImGui::SameLine(0, Theme::S(12.0f));
                ImGui::SetNextItemWidth(ctrlW);
            } else {
                ImGui::SetNextItemWidth(w);
            }
            if (ImGui::Combo(T("##lang_select", "##pilih_bahasa", "##выбор_языка"), &g_Lang, languages, IM_ARRAYSIZE(languages))) {
                g_Preferences.set("Language", g_Lang);
            }
            DrawPrefSliderInt("Scrollbar Size", T("Scrollbar Size", "Ukuran Scrollbar", "Размер полосы"), &g_ScrollbarSize, 8, 32);
        }
        EndCard();

        DrawSubHeader(T("Performance", "Performa", "Производительность"));
        DrawCard();
        DrawToggle("Show FPS", T("Show FPS", "Tampilkan FPS", "Показать FPS"), &g_ShowFPS,
                   [](const char*, bool v) { g_Preferences.set("Show FPS", v); });
        if (g_ShowFPS) {
            PushNestIndent();
            DrawSubHeader(T("FPS Position", "Posisi FPS", "Позиция FPS"));
            DrawPrefSliderInt("FPS Pos X", "X", &fpsPosX, 0, g_NazgGUI.getScreenWidth());
            DrawPrefSliderInt("FPS Pos Y", "Y", &fpsPosY, 0, g_NazgGUI.getScreenHeight());
            PopNestIndent();
        }
        EndCard();

        DrawSubHeader(T("Screen Recording", "Rekam Layar", "Запись экрана"));
        DrawCard();
        {
            int sw = NazgGUI::Get().getScreenWidth();
            int sh = NazgGUI::Get().getScreenHeight();

            ImGui::PushStyleColor(ImGuiCol_Text, Theme::TextSecondary);
            ImGui::Text("Resolution: %d x %d  (--size %dx%d)", sw, sh, sw, sh);
            ImGui::Text("Output: /sdcard/mlbb_<timestamp>.mp4");
            ImGui::PopStyleColor();
            ImGui::Dummy(ImVec2(0, Theme::S(4)));

            ImGui::TextUnformatted("Bitrate:");
            ImGui::SameLine(0, Theme::S(10));
            const char* bitrateLabels[] = { "50 Mbps", "80 Mbps", "100 Mbps" };
            int bitrateValues[] = { 50, 80, 100 };
            for (int b = 0; b < 3; b++) {
                if (b > 0) ImGui::SameLine(0, Theme::S(10));
                if (ImGui::RadioButton(bitrateLabels[b], &g_recordingBitrateMbps, bitrateValues[b]) && g_isRecording) {
                    g_isRecording = false;
                }
            }

            ImGui::Dummy(ImVec2(0, Theme::S(6)));
            float bw = RowWidth();
            if (!g_isRecording) {
                ImGui::PushStyleColor(ImGuiCol_Button, Theme::AccentDim);
                if (ImGui::Button(T(ICON_FA_VIDEO "  Start Recording", ICON_FA_VIDEO "  Mulai Rekam", ICON_FA_VIDEO "  Начать запись"),
                                  ImVec2(bw, Theme::S(Theme::ButtonH)))) {
                    StartScreenRecord();
                }
                ImGui::PopStyleColor();
            } else {
                ImGui::PushStyleColor(ImGuiCol_Button, Theme::DangerDim);
                if (ImGui::Button(T(ICON_FA_STOP "  Stop Recording", ICON_FA_STOP "  Hentikan Rekam", ICON_FA_STOP "  Остановить запись"),
                                  ImVec2(bw, Theme::S(Theme::ButtonH)))) {
                    StopScreenRecord();
                }
                ImGui::PopStyleColor();
            }
        }
        EndCard();
    }

    // ========================================================================
    //  PAGE: EXIT   (centered confirm card)
    // ========================================================================
    inline void DrawExitPage() {
        ImVec2 avail = ImGui::GetContentRegionAvail();
        float cardW = avail.x * 0.62f;
        if (cardW < Theme::S(300.0f)) cardW = avail.x;
        float btnH = Theme::S(Theme::ButtonH);
        float qH = ImGui::GetTextLineHeight() * 2.0f + Theme::S(Theme::CardPad) * 2.0f
                 + Theme::S(8.0f) + btnH + Theme::S(Theme::CardPad);
        float topPad = (avail.y - qH) * 0.5f;
        if (topPad > 0.0f) ImGui::Dummy(ImVec2(0, topPad));

        float x0 = ImGui::GetCursorScreenPos().x + (avail.x - cardW) * 0.5f;
        ImGui::SetCursorScreenPos(ImVec2(x0, ImGui::GetCursorScreenPos().y));
        float yStart = ImGui::GetCursorScreenPos().y;
        ImGui::BeginGroup();
        float innerW = cardW - Theme::S(Theme::CardPad) * 2.0f;

        ImGui::Dummy(ImVec2(cardW, Theme::S(Theme::CardPad)));
        {
            const char* q = T("Are you sure you want to exit?", "Yakin ingin keluar?", "Точно хотите выйти?");
            float qw = ImGui::CalcTextSize(q).x;
            float qx = x0 + (cardW - qw) * 0.5f;
            if (qx < x0) qx = x0;
            ImGui::SetCursorScreenPos(ImVec2(qx, ImGui::GetCursorScreenPos().y));
            ImGui::PushStyleColor(ImGuiCol_Text, Theme::TextPrimary);
            ImGui::TextUnformatted(q);
            ImGui::PopStyleColor();
            ImGui::Dummy(ImVec2(cardW, Theme::S(2.0f)));
            const char* sub = T("The menu and game will close.",
                                "Menu dan game akan ditutup.",
                                "Меню и игра будут закрыты.");
            float sw = ImGui::CalcTextSize(sub).x;
            float sx = x0 + (cardW - sw) * 0.5f;
            if (sx < x0) sx = x0;
            ImGui::SetCursorScreenPos(ImVec2(sx, ImGui::GetCursorScreenPos().y));
            ImGui::PushStyleColor(ImGuiCol_Text, Theme::TextSecondary);
            ImGui::TextUnformatted(sub);
            ImGui::PopStyleColor();
        }
        ImGui::Dummy(ImVec2(cardW, Theme::S(8.0f)));

        float gap = Theme::S(8.0f);
        float bw = (innerW - gap) * 0.5f;
        ImGui::SetCursorScreenPos(ImVec2(x0 + Theme::S(Theme::CardPad), ImGui::GetCursorScreenPos().y));
        ImGui::PushStyleColor(ImGuiCol_Button, Theme::Danger);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(1.0f, 0.42f, 0.42f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.78f, 0.22f, 0.22f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, Theme::RadiusButton);
        if (ImGui::Button(T("Yes, Exit", "Ya, Keluar", "Да, выйти"), ImVec2(bw, btnH))) {
            p_showMenu = false;
            wantToExit = true;
        }
        ImGui::PopStyleColor(4);
        ImGui::PopStyleVar();
        ImGui::SameLine(0, gap);
        ImGui::PushStyleColor(ImGuiCol_Button, Theme::BgRaised);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, Theme::RadiusButton);
        if (ImGui::Button(T("No, Stay", "Tidak, Tetap", "Нет, остаться"), ImVec2(bw, btnH)))
            page = 1;
        ImGui::PopStyleColor();
        ImGui::PopStyleVar();
        ImGui::Dummy(ImVec2(cardW, Theme::S(Theme::CardPad)));

        ImVec2 gMin(x0, yStart);
        ImVec2 gMax(x0 + cardW, ImGui::GetCursorScreenPos().y);
        ImGui::EndGroup();
        ImDrawList* qdl = ImGui::GetWindowDrawList();
        qdl->ChannelsSplit(2);
        qdl->ChannelsSetCurrent(0);
        qdl->AddRectFilled(gMin, gMax, U32(Theme::BgPanel), Theme::RadiusPanel);
        qdl->AddRect(gMin, gMax, U32(Theme::Danger), Theme::RadiusPanel, 0, 1.5f);
        qdl->ChannelsMerge();
    }

    // ========================================================================
    //  MAIN MENU
    // ========================================================================
    void ShowMenu() {

        if (!AuthSession::I().IsMenuAllowed()) {
            if (p_showMenu) {
                ImGui::SetNextWindowPos(ImVec2(g_NazgGUI.getScreenWidth() * 0.5f, g_NazgGUI.getScreenHeight() * 0.5f),
                                        ImGuiCond_Always, ImVec2(0.5f, 0.5f));
                ImGui::Begin("vascalvip", &p_showMenu, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);
                ImGui::Text("License inactive. Restart the tool.");
                ImGui::End();
            }
            return;
        }

        static bool s_PrefsLoaded = false;
        if (!s_PrefsLoaded) {
            ReloadUiPrefs();
            s_PrefsLoaded = true;
        }

        static float s_navAnim[7] = { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };

        // ========================================
        // Main Menu Window
        // ========================================
        ImGui::SetNextWindowPos(ImVec2(g_NazgGUI.getScreenWidth() * 0.5f, g_NazgGUI.getScreenHeight() * 0.5f),
                                ImGuiCond_Always, ImVec2(0.5f, 0.5f));
        if (p_showMenu && !s_positionAdjust) {
            ApplyPremiumTheme();

            float menuW = 1000.0f * g_NazgGUI.getScale();
            float menuH = 700.0f * g_NazgGUI.getScale();
            if (menuW > g_NazgGUI.getScreenWidth() * 0.92f) menuW = g_NazgGUI.getScreenWidth() * 0.92f;
            if (menuH > g_NazgGUI.getScreenHeight() * 0.88f) menuH = g_NazgGUI.getScreenHeight() * 0.88f;
            ImGui::SetNextWindowSize(ImVec2(menuW, menuH), ImGuiCond_Always);
            const char* modeName = strcmp(activeBackend().name(), "syscall") == 0 ? "External" : "Kernel";
            static char menuTitle[64] = {};
            snprintf(menuTitle, sizeof(menuTitle), "@vascalvip | MLBB (%s)", modeName);
            ImGui::Begin(menuTitle, &p_showMenu, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);

            const char* tabLabels[7] = {
                T("Minimap", "Peta", "Миникарта"),
                T("ESP", "ESP", "ESP"),
                T("Auto Skill", "Skill Otomatis", "Авто Скилл"),
                T("Drone View", "Drone View", "Дрон"),
                T("Room Info", "Info Ruangan", "Комната"),
                T("Settings", "Pengaturan", "Настройки"),
                T("Exit", "Keluar", "Выход"),
            };
            const char* tabIcons[7] = { ICON_FA_MAP, ICON_FA_EYE, ICON_FA_BOLT, ICON_FA_CROSSHAIRS, ICON_FA_USERS, ICON_FA_GEAR, ICON_FA_POWER_OFF };

            // ========================================
            // Header - page context: where am I / what is on
            // ========================================

            // ========================================
            // Navigation - segmented pill tabs + separated destructive Exit
            // ========================================
            {
                float gap    = Theme::S(Theme::TabGap);
                float avail  = ImGui::GetContentRegionAvail().x;
                float tabW   = (avail - gap * 6.0f) / 7.0f;
                float navH   = Theme::S(Theme::NavHeight);

                for (int ti = 0; ti < 7; ti++) {
                    if (ti > 0) ImGui::SameLine(0, gap);
                    ImGui::PushID(200 + ti);
                    bool active = (page == ti + 1);
                    bool isExit = (ti == 6);
                    s_navAnim[ti] = Theme::AnimStep(s_navAnim[ti], active ? 1.0f : 0.0f);
                    if (DrawNavItem(tabIcons[ti], tabLabels[ti], tabW, navH, s_navAnim[ti], active, isExit)) page = ti + 1;
                    ImGui::PopID();
                }

                ImGui::Dummy(ImVec2(0, Theme::S(4.0f)));
                DrawDivider();
            }

            // ========================================
            // Content
            // ========================================
            float footerH = ImGui::GetTextLineHeight() + Theme::S(Theme::FooterH);
            ImGui::BeginChild("FeatureItems", ImVec2(0, -footerH), true);
            switch (page) {
                case 1: DrawMinimapPage();   break;
                case 2: DrawEspPage();       break;
                case 3: DrawAutoSkillPage(); break;
                case 4: DrawDroneViewPage(); break;
                case 5: DrawRoomInfoPage();  break;
                case 6: DrawSettingsPage();  break;
                case 7: DrawExitPage();      break;
                default: page = 1;           break;
            }
            ImGui::EndChild();

            // ========================================
            // Footer / status
            // ========================================
            {
                float w = ImGui::GetContentRegionAvail().x;
                ImVec2 fp = ImGui::GetCursorScreenPos();
                float lh = ImGui::GetTextLineHeight();
                float rowH = Theme::S(Theme::FooterH);
                ImDrawList* dl = ImGui::GetWindowDrawList();
                dl->AddLine(ImVec2(fp.x, fp.y), ImVec2(fp.x + w, fp.y), U32(Theme::Border), 1.0f);

                float cy = fp.y + rowH * 0.5f;
                int nActive = ActiveFeatureCount();
                dl->AddCircleFilled(ImVec2(fp.x + Theme::S(4.0f), cy), Theme::S(3.5f),
                                    U32(nActive > 0 ? Theme::Success : Theme::TextMuted));
                char sbuf[64];
                snprintf(sbuf, sizeof(sbuf), "%d %s", nActive, T("active", "aktif", "активно"));
                dl->AddText(ImVec2(fp.x + Theme::S(13.0f), cy - lh * 0.5f), U32(Theme::TextSecondary), sbuf);

                char pbuf[64];
                snprintf(pbuf, sizeof(pbuf), "%s  %d/7", tabLabels[page >= 1 && page <= 7 ? page - 1 : 0], page);
                float pw = ImGui::CalcTextSize(pbuf).x;
                float px = fp.x + w - pw - (g_isRecording ? Theme::S(56.0f) : 0.0f);
                dl->AddText(ImVec2(px, cy - lh * 0.5f), U32(Theme::TextMuted), pbuf);

                if (g_isRecording) {
                    float rw = ImGui::CalcTextSize("REC").x;
                    dl->AddCircleFilled(ImVec2(fp.x + w - rw - Theme::S(11.0f), cy), Theme::S(3.5f), U32(Theme::Danger));
                    dl->AddText(ImVec2(fp.x + w - rw, cy - lh * 0.5f), U32(Theme::Danger), "REC");
                }
                ImGui::Dummy(ImVec2(w, rowH));
            }

            ImGui::End();
        }

        // ========================================
        // Position adjust overlay: main menu hides so the
        // Retri/Switch buttons stay visible while dragging.
        // ========================================
        if (p_showMenu && s_positionAdjust) {
            ApplyPremiumTheme();
            float pw = g_NazgGUI.getScreenWidth() * 0.6f;
            if (pw > 620.0f) pw = 620.0f;
            if (pw < 320.0f) pw = 320.0f;
            ImGui::SetNextWindowPos(ImVec2(g_NazgGUI.getScreenWidth() * 0.5f, g_NazgGUI.getScreenHeight() * 0.12f),
                                    ImGuiCond_Always, ImVec2(0.5f, 0.0f));
            ImGui::SetNextWindowSize(ImVec2(pw, 0.0f), ImGuiCond_Always);
            ImGui::Begin(T("Button Position", "Posisi Tombol", "Позиция кнопки"), nullptr,
                         ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_AlwaysAutoResize);
            if (s_adjustWhich == 0) {
            DrawSubHeader(T("Retri Button", "Tombol Retri", "Кнопка Ретри"));
            {
                float rx = g_Preferences.get<float>("RetriBtn_ X");
                float ry = g_Preferences.get<float>("RetriBtn_ Y");
                if (rx == 0) rx = g_NazgGUI.getScreenWidth() * 0.5f;
                if (ry == 0) ry = g_NazgGUI.getScreenHeight() * 0.5f;
                DrawPrefSliderFloat("RetriBtn_ X", "X", &rx, 0, (float)g_NazgGUI.getScreenWidth(), "%.0f");
                DrawPrefSliderFloat("RetriBtn_ Y", "Y", &ry, 0, (float)g_NazgGUI.getScreenHeight(), "%.0f");
            }
            }
            if (s_adjustWhich == 1 && Features::Skill::retri_switch) {
                DrawSubHeader(T("Switch Button", "Tombol Switch", "Кнопка Свитч"));
                float sx = g_Preferences.get<float>("SwitchBtn_ X");
                float sy = g_Preferences.get<float>("SwitchBtn_ Y");
                if (sx == 0) sx = g_NazgGUI.getScreenWidth() * 0.5f;
                if (sy == 0) sy = g_NazgGUI.getScreenHeight() * 0.5f;
                DrawPrefSliderFloat("SwitchBtn_ X", "X", &sx, 0, (float)g_NazgGUI.getScreenWidth(), "%.0f");
                DrawPrefSliderFloat("SwitchBtn_ Y", "Y", &sy, 0, (float)g_NazgGUI.getScreenHeight(), "%.0f");
            }
            if (s_adjustWhich == 5 && Features::Item::enable) {
                DrawSubHeader(T("Esp Panel Position", "Posisi Esp Panel", "Позиция Esp Panel"));
                DrawPrefSliderFloat("Intel Offset X", "X Offset", &Features::Item::intel_offset_x, -800.0f, 800.0f, "%.0f");
                DrawPrefSliderFloat("Intel Offset Y", "Y Offset", &Features::Item::intel_offset_y, -400.0f, 400.0f, "%.0f");
                if (ImGui::Button(T("Reset to Top-Right", "Reset ke Kanan Atas", "Сброс вправо-вверх"),
                                  ImVec2(RowWidth(), Theme::S(Theme::ButtonH)))) {
                    Features::Item::intel_offset_x = 0.0f;
                    Features::Item::intel_offset_y = 0.0f;
                    g_Preferences.set("Intel Offset X", 0.0f);
                    g_Preferences.set("Intel Offset Y", 0.0f);
                }
            }
            ImGui::Dummy(ImVec2(0, Theme::S(4.0f)));
            if (ImGui::Button(T("Done", "Selesai", "Готово"), ImVec2(RowWidth(), Theme::S(Theme::ButtonH))))
                s_positionAdjust = false;
            ImGui::End();
        }

        // ========================================
        // FPS overlay (unchanged behaviour)
        // ========================================
        if (g_ShowFPS)
        {
            static int lastFps = 0, lastMs = 0;
            static double lastUpdate = 0.0;
            double now = ImGui::GetTime();
            if (now - lastUpdate >= 0.3) {
                float fps = ImGui::GetIO().Framerate;
                lastFps = (int)(fps + 0.5f);
                lastMs = (int)(1000.0f / (fps > 0.0f ? fps : 1.0f) + 0.5f);
                lastUpdate = now;
            }

            static ImVec2 textSize(0, 0);
            if (textSize.x == 0.0f) {
                textSize = ImGui::CalcTextSize("FPS: 999  (999 ms)");
            }

            float padX = 12.0f, padY = 6.0f;
            float boxW = textSize.x + padX * 2.0f;
            float boxH = textSize.y + padY * 2.0f;

            if (fpsPosX == -1.0f) {
                fpsPosX = (g_NazgGUI.getScreenWidth() / 2.0f) - (boxW / 2.0f);
            }

            ImU32 color;
            if (lastFps >= 55)   color = IM_COL32(80, 220, 100, 255);
            else if (lastFps >= 30) color = IM_COL32(255, 200, 50, 255);
            else                   color = IM_COL32(255, 60, 60, 255);

            ImDrawList* draw = ImGui::GetForegroundDrawList();
            float x = (float)fpsPosX, y = (float)fpsPosY;

            draw->AddRectFilled(ImVec2(x, y), ImVec2(x + boxW, y + boxH),
                IM_COL32(0, 0, 0, 160), 6.0f);
            draw->AddRect(ImVec2(x, y), ImVec2(x + boxW, y + boxH),
                color, 6.0f, 0, 1.5f);

            float fpsLabelW = ImGui::CalcTextSize("FPS: ").x;
            float fpsMaxW = ImGui::CalcTextSize("999").x;
            float msMaxW = ImGui::CalcTextSize("(999 ms)").x;
            float fpsX = x + padX + fpsLabelW + fpsMaxW;
            float msX = x + boxW - padX - msMaxW;

            char fpsBuf[8];
            char msBuf[16];
            sprintf(fpsBuf, "%d", lastFps);
            sprintf(msBuf, "(%d ms)", lastMs);
            float fpsW = ImGui::CalcTextSize(fpsBuf).x;
            float msW = ImGui::CalcTextSize(msBuf).x;

            draw->AddText(ImVec2(x + padX, y + padY), color, "FPS: ");
            draw->AddText(ImVec2(fpsX - fpsW, y + padY), color, fpsBuf);
            draw->AddText(ImVec2(msX + msMaxW - msW, y + padY), color, msBuf);
        }

    }
}
#endif
