#ifndef NAZG_DRAW_H
#define NAZG_DRAW_H

#include "imgui.h"
#include "Vector2.hpp"
#include <algorithm>
#include <cmath>

namespace Draw {

    namespace Utils {
        Vector2 WorldToMinimap(uint CampType, Vector3 HeroPosition, int mapSize, int mapX, int mapY) {
            float angle = (CampType == 2 ? 314.60f : 134.76f) * 0.017453292519943295;
            float angleCos = (float)cos(angle);
            float angleSin = (float)sin(angle);
            Vector2 Res0;
            Res0.X = (angleCos * HeroPosition.X - angleSin * (HeroPosition.Z * -1)) / 74.11f;
            Res0.Y = (angleSin * HeroPosition.X + angleCos * (HeroPosition.Z * -1)) / 74.11f;
            Vector2 Res1;
            Res1.X = (Res0.X * mapSize) + mapX + mapSize / 2.f;
            Res1.Y = (Res0.Y * mapSize) + mapY + mapSize / 2.f;
            return Res1;
        }

        bool isOutsideScreen(Vector2 pos, Vector2 screen) {
            if (pos.Y <= 0) return true;
            if (pos.X >= screen.X) return true;
            if (pos.Y >= screen.Y) return true;
            return pos.X <= 0;
        }

        Vector2 PushToScreenBorder(Vector2 localPos, Vector2 targetPos, Vector2 screenSize, int margin = 25 * g_NazgGUI.getScale()) {
            Vector2 dir = targetPos - localPos;
            if (dir.X == 0 && dir.Y == 0) return localPos;

            float angle = atan2(dir.Y, dir.X);
            float cosA = cos(angle);
            float sinA = sin(angle);

            float left = margin;
            float right = screenSize.X - margin;
            float top = margin;
            float bottom = screenSize.Y - margin;

            float dx = (cosA > 0) ? (right - localPos.X) / cosA : (left - localPos.X) / cosA;
            float dy = (sinA > 0) ? (bottom - localPos.Y) / sinA : (top - localPos.Y) / sinA;

            float scale = std::min(abs(dx), abs(dy));
            Vector2 edgePos = localPos + Vector2(cosA * scale, sinA * scale);

            edgePos.X = std::clamp(edgePos.X, left, right);
            edgePos.Y = std::clamp(edgePos.Y, top, bottom);

            return edgePos;
        }

        }

    // Menu-theme HP ramp: Success -> Warning -> Danger.
    inline ImU32 GetHPColor(float ratio) {
        if (ratio >= 1.0f) return IM_COL32(52, 222, 115, 255);
        if (ratio > 0.75f) return IM_COL32(140, 230, 110, 255);
        if (ratio > 0.50f) return IM_COL32(255, 180, 0, 255);
        if (ratio > 0.25f) return IM_COL32(255, 130, 60, 255);
        return IM_COL32(239, 83, 83, 255);
    }

    inline ImU32 GetPremiumHPBg() {
        return IM_COL32(10, 12, 16, 210);
    }

    // Menu-theme accents for ESP geometry (matches pill-tab Accent set).
    inline ImU32 EspAccent() { return IM_COL32(115, 178, 255, 255); }
    inline ImU32 EspEdge()   { return IM_COL32(0, 0, 0, 200); }

    void CornerBox(ImDrawList* drawlist, Vector2 headPos, Vector2 rootPos, ImU32 color, float thickness) {
        float h = std::abs(headPos.Y - rootPos.Y);
        float w = h * 0.65f;
        float halfW = w * 0.5f;
        
        float cx = headPos.X;
        float y1 = headPos.Y;
        float y2 = rootPos.Y;
        
        float left = cx - halfW;
        float right = cx + halfW;
        
        float cornerH = h * 0.12f;
        float cornerW = w * 0.20f;
        
        ImU32 glow = color & 0x40FFFFFF;
        float glowThick = thickness + 3.0f;
        
        ImVec2 tl(left, y1), tr(right, y1), bl(left, y2), br(right, y2);
        
        auto DrawCorner = [&](ImVec2 p, float dx, float dy) {
            drawlist->AddLine(p, ImVec2(p.x + dx, p.y), glow, glowThick);
            drawlist->AddLine(p, ImVec2(p.x + dx, p.y), color, thickness);
            drawlist->AddLine(p, ImVec2(p.x, p.y + dy), glow, glowThick);
            drawlist->AddLine(p, ImVec2(p.x, p.y + dy), color, thickness);
        };

        DrawCorner(tl,  cornerW,  cornerH);
        DrawCorner(tr, -cornerW,  cornerH);
        DrawCorner(bl,  cornerW, -cornerH);
        DrawCorner(br, -cornerW, -cornerH);
    }

    void HP(ImDrawList *drawlist, Vector2 rootPos, Vector2 headPos, int currentHp, int maxHp) {
        float h = std::abs(rootPos.Y - headPos.Y);
        float w = h * 0.65f;
        float halfW = w * 0.5f;
        
        float left = headPos.X - halfW;
        
        float barWidth = 5.0f * g_NazgGUI.getScale();
        float spacing = 4.0f * g_NazgGUI.getScale();
        float x = (int)(left - barWidth - spacing);
        float y = (int)headPos.Y;
        
        float ratio = std::clamp((float)currentHp / maxHp, 0.0f, 1.0f);
        ImU32 col = GetHPColor(ratio);
        ImU32 bg = GetPremiumHPBg();
        ImU32 glow = col & 0x35FFFFFF;
        
        float rounding = 4.0f * g_NazgGUI.getScale();
        
        drawlist->AddRectFilled(ImVec2(x - 1, y - 1), ImVec2(x + barWidth + 1, y + h + 1), glow, rounding + 2.0f);
        drawlist->AddRectFilled(ImVec2(x, y), ImVec2(x + barWidth, y + h), bg, rounding);
        
        float fillH = h * ratio;
        float fillY = y + h - fillH;
        drawlist->AddRectFilled(ImVec2(x, fillY), ImVec2(x + barWidth, y + h), col, rounding);
        
        if (ratio < 1.0f && ratio > 0.0f) {
            drawlist->AddLine(ImVec2(x + 1.5f, fillY + 1.5f), ImVec2(x + barWidth - 1.5f, fillY + 1.5f), IM_COL32(255, 255, 255, 220), 1.5f);
        }
    }

    void HP2(ImDrawList* drawlist, Vector2 screenPos, int currentHp, int maxHp) {
        float scale = g_NazgGUI.getScale();
        float barWidth = 80.0f * scale;
        float barHeight = 6.0f * scale;
        
        ImVec2 tl((int)(screenPos.X - barWidth * 0.5f), (int)(screenPos.Y - barHeight * 0.5f - 15.0f));
        ImVec2 br((int)(screenPos.X + barWidth * 0.5f), (int)(screenPos.Y + barHeight * 0.5f - 15.0f));

        float ratio = std::clamp((float)currentHp / maxHp, 0.0f, 1.0f);
        ImU32 col = GetHPColor(ratio);
        ImU32 bg = GetPremiumHPBg();
        ImU32 glow = col & 0x30FFFFFF;
        float rounding = 4.0f * scale;
        
        drawlist->AddRectFilled(ImVec2(tl.x - 1, tl.y - 1), ImVec2(br.x + 1, br.y + 1), glow, rounding + 2.0f);
        drawlist->AddRectFilled(tl, br, bg, rounding);
        drawlist->AddRectFilled(ImVec2(tl.x, tl.y), ImVec2(tl.x + (barWidth * ratio), br.y), col, rounding);
    }

    // CDs[]: display seconds (0 = ready). remMs[]: raw remaining ms for exact
    // sweep ratio. baseMs[]: table m_SkillColdDown per slot — the sweep depletes
    // over the real CD length instead of the old fixed 20s window; slots with
    // baseMs == 0 fall back to that window.
    void DrawSkillCooldowns(ImDrawList* draw_list, Vector2 pos, int CDs[], const int remMs[], const int baseMs[], int total_cd, ImU32 text_color = IM_COL32_WHITE) {
        float scale = g_NazgGUI.getScale();
        float radius = 13.0f * scale;
        float spacing = 5.0f * scale;
        float thickness = 3.0f * scale;

        float totalWidth = total_cd * (radius * 2.0f + spacing) - spacing;
        Vector2 current = pos;
        current.X -= totalWidth * 0.5f;
        current.Y += 5.0f * scale;

        ImU32 basicSkillColor = IM_COL32(74, 143, 227, 255);
        ImU32 battleSpellColor = IM_COL32(255, 165, 0, 255);
        ImU32 bgColor = IM_COL32(10, 12, 16, 210);
        ImU32 borderColor = IM_COL32(40, 48, 65, 200);

        for(int i = 0; i < total_cd; i++) {
            int cd = CDs[i];
            ImVec2 center((int)(current.X + radius), (int)(current.Y + radius));

            bool isBattleSpell = (i == 3);
            ImU32 accent = isBattleSpell ? battleSpellColor : basicSkillColor;

            draw_list->AddCircleFilled(center, radius, bgColor);
            draw_list->AddCircle(center, radius, borderColor, 32, thickness);

            if (cd <= 0) {
                draw_list->AddCircle(center, radius, accent & 0x50FFFFFF, 32, thickness + 4.0f);
                draw_list->AddCircle(center, radius, accent, 32, thickness);
            } else {
                float window = baseMs[i] > 0 ? (float)baseMs[i] : 20000.0f;
                float frac = (float)remMs[i] / window;
                if (frac > 1.0f) frac = 1.0f;
                if (frac < 0.0f) frac = 0.0f;
                float ratio = 1.0f - frac;
                float angle = ratio * 3.14159f * 2.0f;

                draw_list->PathArcTo(center, radius - thickness * 0.5f, -1.57f, -1.57f + angle, 32);
                draw_list->PathStroke(accent, ImDrawFlags_None, thickness);

                draw_list->AddCircle(center, radius - thickness, IM_COL32(18, 22, 30, 180), 32, thickness * 0.5f);

                char text[8];
                snprintf(text, sizeof(text), "%d", cd);
                float fSize = 14.0f * scale;
                ImVec2 sz = ImGui::GetFont()->CalcTextSizeA(fSize, FLT_MAX, 0.0f, text);
                draw_list->AddText(ImGui::GetFont(), fSize, ImVec2(center.x - sz.x * 0.5f, center.y - sz.y * 0.5f), text_color, text);
            }

            current.X += radius * 2.0f + spacing;
        }
    }

    void Text(ImDrawList *drawlist, Vector2 pos, const char *text, float size, ImU32 color) {
        ImVec2 textWidth = ImGui::GetFont()->CalcTextSizeA(size, FLT_MAX, 0.0f, text) * g_NazgGUI.getScale();
        ImVec2 drawPos((int)(pos.X - (textWidth.x / 2.0f)), (int)pos.Y);
        drawlist->AddText(ImGui::GetFont(), size * g_NazgGUI.getScale(), drawPos, color, text);
    }

    // Menu-theme label: dark edge under light text, readable on any map.
    void TextOutlined(ImDrawList *drawlist, Vector2 pos, const char *text, float size, ImU32 color) {
        float sc = g_NazgGUI.getScale();
        ImVec2 textWidth = ImGui::GetFont()->CalcTextSizeA(size, FLT_MAX, 0.0f, text) * sc;
        ImVec2 drawPos((int)(pos.X - (textWidth.x / 2.0f)), (int)pos.Y);
        float px = 1.0f * sc;
        if (px < 1.0f) px = 1.0f;
        ImU32 edge = EspEdge();
        ImFont* f = ImGui::GetFont();
        float fs = size * sc;
        drawlist->AddText(f, fs, ImVec2(drawPos.x + px, drawPos.y), edge, text);
        drawlist->AddText(f, fs, ImVec2(drawPos.x - px, drawPos.y), edge, text);
        drawlist->AddText(f, fs, ImVec2(drawPos.x, drawPos.y + px), edge, text);
        drawlist->AddText(f, fs, ImVec2(drawPos.x, drawPos.y - px), edge, text);
        drawlist->AddText(f, fs, drawPos, color, text);
    }

    void Line(ImDrawList *drawlist, Vector2 from, Vector2 to, ImU32 color, float thickness) {
        ImVec2 f((int)from.X, (int)from.Y), t((int)to.X, (int)to.Y);
        drawlist->AddLine(f, t, color & 0x40FFFFFF, thickness + 1.0f);
        drawlist->AddLine(f, t, color, thickness);
    }
} 

#endif