#ifndef NAZG_HACK_H
#define NAZG_HACK_H

constexpr int MAX_PLAYER_SIZE = 10;
constexpr int MAX_MONSTER_SIZE = 200;

#include "renderer/Menu.h"
#include "auth/AuthSession.h"
#include "skill_mlbb/UltIcon.h"
#include <algorithm>
#include <unistd.h>
#include <chrono>
#include <cmath>
#include <cstring>
#include <cstdint>
#include <map>
#include <pthread.h>
#include <unordered_map>

namespace Hack {

    inline DraggableCircle retriBtn("RetriBtn");
    inline DraggableCircle retriSwitchBtn("RetriSwitchBtn");

    struct Pointers_t {
        uintptr_t BattleManagerClass;
        uintptr_t BattleManagerStaticFields;
        uintptr_t BattleManagerInstance;

        uintptr_t LogicBattleManagerClassPtr;
        uintptr_t LogicBattleManagerStaticFieldsPtr;
        uintptr_t LogicBattleManagerInstancePtr;
        
        uintptr_t BattleEntityClass;
        uintptr_t BattleEntityStaticFields;
        uintptr_t BattleEntityInstance;
        uintptr_t BattleEntity_m_battlecene;

        uintptr_t BattleScene_m_camera;
        
        uintptr_t CameraInternal;

        void Reset() {
            BattleManagerClass = 0;
            BattleManagerStaticFields = 0;
            BattleManagerInstance = 0;

            LogicBattleManagerClassPtr = 0;
            LogicBattleManagerStaticFieldsPtr = 0;
            LogicBattleManagerInstancePtr = 0;
            
            BattleEntityClass = 0;
            BattleEntityStaticFields = 0;
            BattleEntityInstance = 0;
            BattleEntity_m_battlecene = 0;

            BattleScene_m_camera = 0;
            
            CameraInternal = 0;
        }

        bool ValidatePointers() const {
            constexpr uintptr_t MAX_REASONABLE_OFFSET = 0x10000000;
            if (LogicBattleManagerClassPtr && (LogicBattleManagerClassPtr < g_Module || LogicBattleManagerClassPtr > g_Module + MAX_REASONABLE_OFFSET))
                return false;
            if (BattleManagerClass && (BattleManagerClass < g_Module || BattleManagerClass > g_Module + MAX_REASONABLE_OFFSET))
                return false;
            if (BattleEntityClass && (BattleEntityClass < g_Module || BattleEntityClass > g_Module + MAX_REASONABLE_OFFSET))
                return false;
            return true;
        }

    };

    inline IconManager &iconManager = IconManager::Get();

    inline Pointers_t ptrs;

    inline List<uintptr_t> monsters;
    inline List<uintptr_t> players;
    inline uintptr_t PlayerBuffer[MAX_PLAYER_SIZE] {};
    inline uintptr_t MonsterPtrBuffer[MAX_MONSTER_SIZE] {};
    inline ShowEntity_t MonsterEntityBuffer[MAX_MONSTER_SIZE] {};
    inline Dictionary<int32_t, uintptr_t>::Entry SelfCoolDownBuffer[30] {};
    inline Dictionary<int32_t, uintptr_t>::Entry CoolDownBuffer[30] {};
    // Respawn timer state lives in LogicFacts below.

    // Selena Abyssal Trap (Skill 1): fixed store keyed by stable m_uGuid
    // (never the object address — the game recreates objects).
    struct SelenaTrap {
        uint32_t guid = 0;
        Vector3 world{};
        double lastSeen = 0.0;
        double worldSeen = 0.0; // last sighting in m_ShowMonsters (world list)
        int templateId = 0;
        bool held = false; // picked up — entity follows hero, marker hidden
    };
    inline SelenaTrap g_selenaTraps[16] {};
    // Known Selena guids (up to 4: own + enemy testing, dedup). Selena id=63.
    inline uint32_t g_selenaGuids[4] {};
    inline Vector3 g_selenaPos[4] {};
    inline int g_selenaGuidN = 0;
    inline bool SelenaGuidKnown(uint32_t g) {
        if (g == 0) return false;
        for (int i = 0; i < g_selenaGuidN; i++) if (g_selenaGuids[i] == g) return true;
        return false;
    }
    inline void SelenaGuidAdd(uint32_t g) {
        if (g == 0 || SelenaGuidKnown(g)) return;
        if (g_selenaGuidN >= 4) return;
        g_selenaGuids[g_selenaGuidN++] = g;
    }
    inline void SelenaNotePos(uint32_t g, const Vector3& p) {
        for (int i = 0; i < g_selenaGuidN; i++)
            if (g_selenaGuids[i] == g) { g_selenaPos[i] = p; return; }
    }
    // XZ-only variant: a held trap may sit at hero height — Y must not
    // pollute the held-latch distance test.
    inline float SelenaNearestDistXZ(const Vector3& p) {
        float best = 1e9f;
        for (int i = 0; i < g_selenaGuidN; i++) {
            const Vector3& sp = g_selenaPos[i];
            if (sp.X == 0.0f && sp.Z == 0.0f) continue;
            float dx = sp.X - p.X, dz = sp.Z - p.Z;
            float d = sqrtf(dx * dx + dz * dz);
            if (d < best) best = d;
        }
        return best;
    }
    inline uint32_t g_selenaLastBt = 0;

    // Upsert a trap into the store by stable guid.
    // Abyssal Trap ONLY — template id 631001 (confirmed live in self + enemy
    // logs); other Selena summons (e.g. 632021) are rejected here.
    // Held-in-hero latch: a picked-up trap entity follows its Selena — moving
    // while within 3u (XZ) of a Selena marks it held (marker hidden); >6u
    // hysteresis clears it. A freshly placed trap never moved yet -> shown.
    inline bool SelenaTrapUpsert(uint32_t guid, const Vector3& pos, int templateId) {
        if (guid == 0 || (pos.X == 0.0f && pos.Z == 0.0f)) return false;
        if (templateId != 631001) return false;
        int slot = -1, freeSlot = -1;
        for (int ti = 0; ti < 16; ti++) {
            if (g_selenaTraps[ti].guid == guid) { slot = ti; break; }
            if (freeSlot < 0 && g_selenaTraps[ti].guid == 0) freeSlot = ti;
        }
        bool existed = slot >= 0;
        if (!existed) {
            if (freeSlot < 0) return false;
            slot = freeSlot;
        }
        SelenaTrap& t = g_selenaTraps[slot];
        if (existed) {
            float moved = Vector3::Distance(t.world, pos);
            float dSel = SelenaNearestDistXZ(pos);
            if (dSel <= 3.0f && moved > 0.05f) t.held = true;
            if (dSel > 6.0f) t.held = false;
        }
        t.guid = guid;
        t.world = pos;
        t.lastSeen = ImGui::GetTime();
        t.templateId = templateId;
        return true;
    }
    // Stamp a trap's world-list sighting (m_ShowMonsters). The minimap debug
    // id is drawn from that same list — when a trap is picked up it vanishes
    // there instantly, so gating the marker on worldSeen freshness keeps the
    // diamond in sync with the id instead of lingering for the 3s store GC.
    inline void SelenaTrapNoteWorld(uint32_t g) {
        double now = ImGui::GetTime();
        for (int i = 0; i < 16; i++)
            if (g_selenaTraps[i].guid == g) { g_selenaTraps[i].worldSeen = now; return; }
    }

    // Diggie Auto Alarm Bomb: template id 481001. Bombs are observed from the
    // world summon list, so no owner lookup is required to show every active one.
    struct DiggieAlarmBomb {
        uint32_t guid = 0;
        Vector3 world{};
        double lastSeen = 0.0;
        double worldSeen = 0.0;
    };
    inline DiggieAlarmBomb g_diggieAlarmBombs[16] {};
    inline bool DiggieAlarmBombUpsert(uint32_t guid, const Vector3& pos) {
        if (guid == 0 || (pos.X == 0.0f && pos.Z == 0.0f)) return false;
        int slot = -1, freeSlot = -1;
        for (int i = 0; i < 16; i++) {
            if (g_diggieAlarmBombs[i].guid == guid) { slot = i; break; }
            if (freeSlot < 0 && g_diggieAlarmBombs[i].guid == 0) freeSlot = i;
        }
        if (slot < 0) {
            if (freeSlot < 0) return false;
            slot = freeSlot;
        }
        DiggieAlarmBomb& bomb = g_diggieAlarmBombs[slot];
        bomb.guid = guid;
        bomb.world = pos;
        bomb.lastSeen = ImGui::GetTime();
        return true;
    }
    inline void DiggieAlarmBombNoteWorld(uint32_t guid) {
        double now = ImGui::GetTime();
        for (int i = 0; i < 16; i++)
            if (g_diggieAlarmBombs[i].guid == guid) { g_diggieAlarmBombs[i].worldSeen = now; return; }
    }

    // Abyssal Arrow (Selena Skill 2, id 632021): tracked AFTER release only —
    // drawn solely while worldSeen is fresh (arrow exists in m_ShowMonsters),
    // so a loaded/pre-fire state never shows. _vecDir (ShowSummons 0x9C8)
    // drives the trajectory line for dodging.
    struct SelenaArrow {
        uint32_t guid = 0;
        Vector3 world{};
        Vector3 dir{};
        // Motion-derived heading: the game leaves _vecDir (0x9C8) and
        // m_midLineDirection (0x98C) zero in flight (proven live), so the
        // trajectory comes from consecutive sightings instead. anchor is the
        // last committed position; dir updates only once the arrow has
        // travelled kArrowCommitDist from it (jitter rejection).
        Vector3 anchor{};
        bool hasAnchor = false;
        double lastSeen = 0.0;
        double worldSeen = 0.0;
    };
    inline SelenaArrow g_selenaArrows[4] {};
    inline void SelenaArrowNoteWorld(uint32_t g) {
        double now = ImGui::GetTime();
        for (int i = 0; i < 4; i++)
            if (g_selenaArrows[i].guid == g) { g_selenaArrows[i].worldSeen = now; return; }
    }
    // dirHint = raw _vecDir read; garbage (len outside 0.1..20) keeps the
    // previous good direction instead of corrupting the line.
    inline bool SelenaArrowUpsert(uint32_t guid, const Vector3& pos, const Vector3& dirHint) {
        if (guid == 0 || (pos.X == 0.0f && pos.Z == 0.0f)) return false;
        int slot = -1, freeSlot = -1;
        for (int i = 0; i < 4; i++) {
            if (g_selenaArrows[i].guid == guid) { slot = i; break; }
            if (freeSlot < 0 && g_selenaArrows[i].guid == 0) freeSlot = i;
        }
        if (slot < 0) {
            if (freeSlot < 0) return false;
            slot = freeSlot;
        }
        SelenaArrow& a = g_selenaArrows[slot];
        a.guid = guid;
        a.world = pos;
        float len = sqrtf(dirHint.X * dirHint.X + dirHint.Y * dirHint.Y + dirHint.Z * dirHint.Z);
        if (len > 0.1f && len < 20.0f) a.dir = dirHint;
        // Motion-derived heading (primary source: _vecDir stays zero live).
        // Commit a new heading only after real travel; per-sample jitter
        // (0.0-0.5u) never touches dir, so the line stays stable.
        constexpr float kArrowCommitDist = 2.0f;
        if (!a.hasAnchor) {
            a.anchor = pos;
            a.hasAnchor = true;
        } else {
            float ax = pos.X - a.anchor.X;
            float ay = pos.Y - a.anchor.Y;
            float az = pos.Z - a.anchor.Z;
            float ad = sqrtf(ax * ax + ay * ay + az * az);
            if (ad > kArrowCommitDist) {
                a.dir.X = ax / ad;
                a.dir.Y = ay / ad;
                a.dir.Z = az / ad;
                a.anchor = pos;
            }
        }
        a.lastSeen = ImGui::GetTime();
        return true;
    }

    // Shared tracker for linear summon projectiles. Direction falls back to
    // observed travel because several projectile templates leave _vecDir empty.
    struct LineProjectile {
        uint32_t guid = 0;
        Vector3 world{};
        Vector3 dir{};
        Vector3 anchor{};
        bool hasAnchor = false;
        bool released = false;
        double lastSeen = 0.0;
        double worldSeen = 0.0;
    };
    inline LineProjectile g_moskovSpears[4] {};
    inline LineProjectile g_novariaShots[4] {};

    inline LineProjectile* LineProjectileUpsert(LineProjectile* tracks, int count,
                                                 uint32_t guid, const Vector3& pos,
                                                 const Vector3& dirHint) {
        if (!tracks || count <= 0 || guid == 0 || (pos.X == 0.0f && pos.Z == 0.0f)) return nullptr;
        int slot = -1, freeSlot = -1;
        for (int i = 0; i < count; i++) {
            if (tracks[i].guid == guid) { slot = i; break; }
            if (freeSlot < 0 && tracks[i].guid == 0) freeSlot = i;
        }
        if (slot < 0) {
            if (freeSlot < 0) return nullptr;
            slot = freeSlot;
        }
        LineProjectile& p = tracks[slot];
        p.guid = guid;
        p.world = pos;
        float len = sqrtf(dirHint.X * dirHint.X + dirHint.Y * dirHint.Y + dirHint.Z * dirHint.Z);
        if (len > 0.1f && len < 20.0f) p.dir = dirHint;
        constexpr float kCommitDistance = 2.0f;
        if (!p.hasAnchor) {
            p.anchor = pos;
            p.hasAnchor = true;
        } else {
            float dx = pos.X - p.anchor.X, dy = pos.Y - p.anchor.Y, dz = pos.Z - p.anchor.Z;
            float distance = sqrtf(dx * dx + dy * dy + dz * dz);
            if (distance > kCommitDistance) {
                p.dir.X = dx / distance;
                p.dir.Y = dy / distance;
                p.dir.Z = dz / distance;
                p.anchor = pos;
            }
        }
        p.lastSeen = ImGui::GetTime();
        return &p;
    }

    inline void LineProjectileNoteWorld(LineProjectile* tracks, int count, uint32_t guid) {
        double now = ImGui::GetTime();
        for (int i = 0; i < count; i++)
            if (tracks[i].guid == guid) { tracks[i].worldSeen = now; return; }
    }

    // Diamond marker shared by map + minimap trap rendering.
    // fill = translucent interior (0 = outline only); centerCol 0 = same as col.
    inline void DrawDiamondMarker(ImDrawList* drawlist, float cx, float cy,
                                  float r, ImU32 col, float thick = 2.0f,
                                  ImU32 fill = 0, ImU32 centerCol = 0) {
        if (!drawlist || r <= 0.0f) return;
        ImVec2 t(cx, cy - r), ri(cx + r, cy), b(cx, cy + r), l(cx - r, cy);
        if ((fill >> 24) != 0) {
            drawlist->AddTriangleFilled(t, ri, b, fill);
            drawlist->AddTriangleFilled(t, b, l, fill);
        }
        drawlist->AddLine(t, ri, col, thick);
        drawlist->AddLine(ri, b, col, thick);
        drawlist->AddLine(b, l, col, thick);
        drawlist->AddLine(l, t, col, thick);
        drawlist->AddCircleFilled(ImVec2(cx, cy), r * 0.24f,
                                  centerCol ? centerCol : col);
    }

    inline ImU32 MonsterMinimapColor(int tid) {
        switch (tid) {
            case 2009: case 2006: case 2008: case 2059: return IM_COL32(0x0A, 0xC5, 0x33, 255);
            case 2005: return IM_COL32(0x81, 0x01, 0x80, 255);
            case 2004: return IM_COL32(0xF7, 0x7F, 0x04, 255);
            case 2056: case 2058: return IM_COL32(0x05, 0xBA, 0xD5, 255);
            case 2011: case 2013: return IM_COL32(0xD3, 0xB3, 0x12, 255);
            case 2002: case 2003: case 2192: return IM_COL32(0xDA, 0x37, 0xD4, 255);
            default: return 0;
        }
    }

    inline void DrawMinimapDot(ImDrawList* drawlist, const Vector2& mm, ImU32 color, float radius) {
        drawlist->AddCircleFilled(ImVec2(mm.X, mm.Y), radius, color);
        drawlist->AddCircle(ImVec2(mm.X, mm.Y), radius, IM_COL32(0, 0, 0, 220), 0, 1.5f);
    }

    // Debug: entity id next to its minimap dot, for building ignore lists.
    inline void MiniIdText(ImDrawList* drawlist, const Vector2& mm, int id) {
        char buf[16];
        snprintf(buf, sizeof(buf), "%d", id);
        float fs = Features::Minimap::id_text_size;
        if (fs < 6.0f) fs = 11.0f;
        fs *= g_NazgGUI.getScale();
        ImVec2 sz = ImGui::GetFont()->CalcTextSizeA(fs, FLT_MAX, 0.0f, buf);
        ImVec2 tp(mm.X + 4.0f, mm.Y - sz.y * 0.5f);
        ImU32 edge = IM_COL32(0, 0, 0, 230);
        drawlist->AddText(ImGui::GetFont(), fs, ImVec2(tp.x + 1, tp.y), edge, buf);
        drawlist->AddText(ImGui::GetFont(), fs, ImVec2(tp.x - 1, tp.y), edge, buf);
        drawlist->AddText(ImGui::GetFont(), fs, tp, IM_COL32(255, 235, 0, 255), buf);
    }

    inline void DrawStrokeDigit(ImDrawList* drawlist, const Vector2& mm, int value) {
        char digit[16];
        snprintf(digit, sizeof(digit), "%d", value);
        ImU32 edge = IM_COL32(0, 0, 0, 230);
        Draw::Text(drawlist, Vector2(mm.X + 1.0f, mm.Y), digit, 20.0f, edge);
        Draw::Text(drawlist, Vector2(mm.X - 1.0f, mm.Y), digit, 20.0f, edge);
        Draw::Text(drawlist, Vector2(mm.X, mm.Y + 1.0f), digit, 20.0f, edge);
        Draw::Text(drawlist, Vector2(mm.X, mm.Y - 1.0f), digit, 20.0f, edge);
        Draw::Text(drawlist, Vector2(mm.X + 1.0f, mm.Y + 1.0f), digit, 20.0f, edge);
        Draw::Text(drawlist, Vector2(mm.X + 1.0f, mm.Y - 1.0f), digit, 20.0f, edge);
        Draw::Text(drawlist, Vector2(mm.X - 1.0f, mm.Y + 1.0f), digit, 20.0f, edge);
        Draw::Text(drawlist, Vector2(mm.X - 1.0f, mm.Y - 1.0f), digit, 20.0f, edge);
        Draw::Text(drawlist, mm, digit, 20.0f, IM_COL32(205, 205, 205, 255));
    }

    // Self Visible Check helpers: tower identity + skill-mark reveal
    // (Harley/Novaria-type tracking marks grant vision out of EyeRange).

    inline bool SvIsTowerViewer(const ShowEntity_t& e) {
        if (e.IsTower()) return true;
        if (e.m_iType() != 4) return false;
        int camp = e.m_EntityCampType();
        return camp == 1 || camp == 2;
    }

    inline bool SvSkillEyeMarked(uintptr_t listAddr) {
        if (!listAddr) return false;
        List<uint32_t> l = activeBackend().read<List<uint32_t>>(listAddr);
        int n = l.getSize();
        return n > 0 && n <= 256 && l.isValid();
    }

    // Majors the real minimap covers itself in the last 15s: ours hide then.
    inline bool IsMajorCamp(int tid) {
        return tid == 2002 || tid == 2003 || tid == 2192 || tid == 2004 || tid == 2005
            || tid == 2056 || tid == 2058;
    }

    // Boss-under-attack indicator: background-free and compact (team-fight
    // safe). Text + slim bar only — no plate, spine, border, or gloss.
    // Edge shadows keep it legible over any terrain.
    inline void DrawMonsterWarning(ImDrawList* drawlist, const Vector2& screen,
                                   const char* label, float hp, float maxHp, ImU32 accent,
                                   float yOff = 0.0f) {
        if (!drawlist || !label || maxHp <= 0) return;
        float s = g_NazgGUI.getScale();
        if (s <= 0.0f) s = 1.0f;
        // User "Alert Size" multiplier: 1.0 keeps the stock look exactly.
        float mul = Features::ESP::creep_alert_size;
        if (mul <= 0.0f) mul = 1.0f;
        s *= mul;
        ImFont* font = ImGui::GetFont();
        float fs = ImGui::GetFontSize() * mul;
        float centerX = screen.X * 0.5f;
        float topY = screen.Y * 0.2f + yOff;

        auto edgeText = [drawlist, font, fs](ImVec2 p, ImU32 col, const char* txt) {
            ImU32 edge = IM_COL32(0, 0, 0, 230);
            drawlist->AddText(font, fs, ImVec2(p.x + 1, p.y), edge, txt);
            drawlist->AddText(font, fs, ImVec2(p.x - 1, p.y), edge, txt);
            drawlist->AddText(font, fs, p, col, txt);
        };

        // Line 1: boss name (accent) + status tag (muted), centered as a group.
        ImVec2 nameSize = font->CalcTextSizeA(fs, FLT_MAX, 0.0f, label);
        const char* tag = "UNDER ATTACK";
        ImVec2 tagSize = font->CalcTextSizeA(fs, FLT_MAX, 0.0f, tag);
        float gap = 6.0f * s;
        float lineW = nameSize.x + gap + tagSize.x;
        float y = topY;
        edgeText(ImVec2(centerX - lineW * 0.5f, y), accent, label);
        edgeText(ImVec2(centerX + lineW * 0.5f - tagSize.x, y),
                 IM_COL32(200, 205, 215, 255), tag);
        y += nameSize.y + 3.0f * s;

        // Line 2: slim HP bar with dark outline + 25% ticks.
        float barW = 160.0f * s, barH = 7.0f * s;
        float barX = centerX - barW * 0.5f;
        drawlist->AddRect(ImVec2(barX - 1, y - 1), ImVec2(barX + barW + 1, y + barH + 1),
                          IM_COL32(0, 0, 0, 220));
        float pct = hp / maxHp;
        if (pct > 1.0f) pct = 1.0f;
        if (pct > 0.0f)
            drawlist->AddRectFilled(ImVec2(barX, y),
                                    ImVec2(barX + barW * pct, y + barH), accent);
        for (int qi = 1; qi < 4; qi++) {
            float qx = barX + barW * (float)qi * 0.25f;
            drawlist->AddLine(ImVec2(qx, y), ImVec2(qx, y + barH),
                              IM_COL32(0, 0, 0, 200));
        }
        y += barH + 3.0f * s;

        // Line 3: compact HP numbers (45.2K style).
        char cur[16], max[16], hpBuf[40];
        if (hp >= 1000.0f) snprintf(cur, sizeof(cur), "%.1fK", hp / 1000.0f);
        else snprintf(cur, sizeof(cur), "%.0f", hp);
        if (maxHp >= 1000.0f) snprintf(max, sizeof(max), "%.1fK", maxHp / 1000.0f);
        else snprintf(max, sizeof(max), "%.0f", maxHp);
        snprintf(hpBuf, sizeof(hpBuf), "%s / %s", cur, max);
        ImVec2 hpSize = font->CalcTextSizeA(fs, FLT_MAX, 0.0f, hpBuf);
        edgeText(ImVec2(centerX - hpSize.x * 0.5f, y),
                 IM_COL32(240, 243, 248, 255), hpBuf);
    }

    inline bool AimIsMonster(int id) {
        switch (id) {
            case 2002: case 2003: case 2192: case 2004: case 2005: case 2006:
            case 2008: case 2009: case 2011: case 2012: case 2013: case 2056:
            case 2058: case 2059: case 2072:
            case 2220: case 2221: case 2222: case 2223: case 2224:
            case 2225: case 2226: case 2227:
                return true;
            default: return false;
        }
    }

    // Donor exclusion taxonomy for minimap objects: type 3 = base, type 6 =
    // clouds/invisible props/shields, neutral pseudo-turrets (camp -3,
    // ids 2171/2175). Cyclone eyes and minor structures stay off the map.
    inline bool MiniDotIgnored(const ShowEntity_t& monster) {
        int t = monster.m_iType();
        if (t == 3 || t == 6) return true;
        int id = monster.m_ID();
        if (id == 2171 || id == 2175) return true;
        int camp = monster.m_EntityCampType();
        if (!monster.IsSoldier() && !AimIsMonster(id) && (camp != 1 && camp != 2)) return true;
        return false;
    }

    // Ultimate tracker: skill-3 key with 4th-skill probe. The true ult is
    // whichever carries the longer cooldown. ultUnlocked: ShowPlayer.m_Level
    // (blob 0x1A0) >= table m_NeedLevel for the ult skill — sub-level players
    // show no ult badge instead of a fake "ready" one.
    struct UltState {
        int heroId = 0;
        int hp = 1;
        int maxHp = 1;
        int cd = 0;
        int key = 30;
        bool ultUnlocked = false;
        int ultNeedLevel = 0;
    };

    inline std::map<uint32_t, UltState> g_ultStates;

    // Battle-spell tracker: summon-skill key per enemy.
    struct SpellState {
        int heroId = 0;
        int spellId = 0;
        int hp = 1;
        int maxHp = 1;
        int cd = 0;
    };
    inline std::map<uint32_t, SpellState> g_spellStates;

    // Enemy order for the intel row: rebuilt from PlayerBuffer so chips match
    // the in-game team order instead of std::map guid order.
    inline std::vector<uint32_t> g_intelOrder;

    // Phase 2b recall audit: transition-only debug state per enemy.
    // Logs ShowSkillComp sing-FSM changes; never interprets, never alerts.
    struct RecallFsmDbg {
        uint32_t curId = 0;
        int skillId = 0;
        bool start = false;
        bool over = false;
        bool fin = false;
        bool logged = false;
    };
    inline std::map<uint32_t, RecallFsmDbg> g_recallFsmDbg;

    // Phase 3 recall confirm: validated constants from Phase 2b log evidence.
    // kRecallSkillId is VERSION-SPECIFIC (observed 20000 on 2.2.16.12322,
    // never on normal skills); revalidate after major game updates.
    constexpr int kRecallSkillId = 20000;
    constexpr int64_t kRecallSpawnGraceMs = 15000;
    constexpr int64_t kRecallCorrWindowMs = 8000;
    constexpr int64_t kRecallArmWindowMs = 15000;
    constexpr int64_t kRecallPresenceMs = 8000;   // continuous scan presence to rule out respawn
    constexpr int64_t kRecallGapMs = 3000;       // absence longer than this restarts presence
    constexpr int64_t kRecallRespawnGapMs = 15000; // absence longer than this = respawn calibration
    constexpr float kRecallJumpMin = 15.0f;      // world units within one sample
    constexpr float kRecallFountainR = 8.0f;    // world units around learned fountain
    constexpr double kRecallIndicatorSec = 4.0;
    constexpr double kRecallScanSec = 0.25;      // recall FSM sampling (rest of ItemScan stays 1 Hz)

    struct RecallTrack {
        Vector3 lastPos = Vector3::Zero();
        bool hasPos = false;
        int64_t firstSeenMs = 0;   // start of current continuous-presence streak
        int64_t lastSeenMs = 0;
        bool armed = false;
        int64_t armedMs = 0;
        int heroId = 0;            // captured at ARM for the screen card
        int64_t durMs = 5000;      // channel length from singTime sample
        bool overSeen = false;
        int64_t overMs = 0;
        double indicateUntil = 0.0; // ImGui::GetTime domain, read by ESP loop
    };
    inline std::map<uint32_t, RecallTrack> g_recallTracks;
    // Own fountain (Loop body resolves it every frame before ItemScan runs).
    // Moved up from below so the recall confirm layer can mirror it.
    inline Vector3 OwnBaseWorld;
    inline bool OwnBaseSet = false;
    inline uint32_t LastMapBt = 0;
    // Consensus fountain: landing-vote clustering. Mirror seed (enemy
    // fountain = -OwnBaseWorld, point-symmetric map) qualifies immediately;
    // recall landings and respawn reappearances keep voting, so late-attached
    // sessions converge instead of failing closed. Highest-count cluster
    // with >= 3 votes wins; portal exits scatter as count-1/2 noise and can
    // never win. Bounded: 8 clusters, no decay.
    struct FountainVote {
        float x = 0.0f;
        float z = 0.0f;
        int n = 0;
    };
    inline FountainVote g_fountainClusters[8] = {};
    inline bool g_mirrorSeeded = false;
    inline int FountainBest() {
        int best = -1;
        for (int i = 0; i < 8; i++)
            if (g_fountainClusters[i].n >= 3 &&
                (best < 0 || g_fountainClusters[i].n > g_fountainClusters[best].n))
                best = i;
        return best;
    }
    inline void FountainCast(float x, float z, int weight) {
        int slot = -1;
        for (int i = 0; i < 8; i++) {
            if (g_fountainClusters[i].n == 0) { if (slot < 0) slot = i; continue; }
            float dx = x - g_fountainClusters[i].x;
            float dz = z - g_fountainClusters[i].z;
            if (dx * dx + dz * dz <= kRecallFountainR * kRecallFountainR) { slot = i; break; }
        }
        if (slot < 0) { // full: nearest absorbs
            float bd = 1e30f;
            for (int i = 0; i < 8; i++) {
                float dx = x - g_fountainClusters[i].x;
                float dz = z - g_fountainClusters[i].z;
                float d = dx * dx + dz * dz;
                if (d < bd) { bd = d; slot = i; }
            }
        }
        int before = FountainBest();
        FountainVote &c = g_fountainClusters[slot];
        c.x = (c.x * c.n + x * (float)weight) / (float)(c.n + weight);
        c.z = (c.z * c.n + z * (float)weight) / (float)(c.n + weight);
        c.n += weight;
        int after = FountainBest();
        if (after >= 0 && after != before)
            LOGE("[Recall] FOUNTAIN x=%.1f z=%.1f votes=%d",
                 g_fountainClusters[after].x, g_fountainClusters[after].z, g_fountainClusters[after].n);
    }

    // Screen recall alert: "<Name> IS RECALLING" + live channel progress.
    // NOTE: no "<Name> RECALLED" flash — removed per user request; the
    // minimap teal ring is the sole completion indicator. Render-side expiry
    // keeps dead or stale tracks from lingering without a scan pass.
    inline void DrawRecallAlerts(ImDrawList* drawlist, const Vector2& screen, int64_t battleTime) {
        if (!Features::ESP::esp_recall) return;
        float s = g_NazgGUI.getScale();
        if (s <= 0.0f) s = 1.0f;
        float y = screen.Y * 0.30f;
        for (auto& kv : g_recallTracks) {
            const RecallTrack& rt = kv.second;
            // Channel card only while the channel is actually running: once
            // over is seen (cancel or complete) the bar stops immediately
            // instead of filling out the nominal duration.
            bool channeling = rt.armed && !rt.overSeen && battleTime >= rt.armedMs &&
                              battleTime < rt.armedMs + rt.durMs + 2000;
            if (!channeling) continue;
            const char* name = HeroNameById(rt.heroId);
            char line[64];
            ImU32 accent = IM_COL32(80, 220, 170, 255);
            snprintf(line, sizeof(line), "%s IS RECALLING", name);
            Draw::TextOutlined(drawlist, Vector2(screen.X * 0.5f, y), line, 22.0f, accent);
            y += 24.0f * s;
            float bw = 200.0f * s, bh = 8.0f * s;
            float bx = screen.X * 0.5f - bw * 0.5f;
            drawlist->AddRect(ImVec2(bx - 1, y - 1), ImVec2(bx + bw + 1, y + bh + 1),
                              IM_COL32(0, 0, 0, 220));
            float pct = rt.durMs > 0 ? (float)(battleTime - rt.armedMs) / (float)rt.durMs : 1.0f;
            if (pct < 0.0f) pct = 0.0f;
            if (pct > 1.0f) pct = 1.0f;
            if (pct > 0.0f)
                drawlist->AddRectFilled(ImVec2(bx, y), ImVec2(bx + bw * pct, y + bh), accent);
            y += bh + 10.0f * s;
        }
    }

    // Shared ready-flash: text only, boss-warning anchor, dynamic flash.
    inline float AlertFlash(ImDrawList* drawlist, const Vector2& screen, float ayy,
                            const char* text, ImU32 accent) {
        float s = g_NazgGUI.getScale();
        if (s <= 0.0f) s = 1.0f;
        float t = (float)ImGui::GetTime();

        // --- typography -------------------------------------------------------
        // Balanced HUD size (down from 44px); measured dynamically, scale-aware.
        float baseFs = 30.0f * s;

        // --- subtle animation: one slow sine drives everything, no rainbow ----
        float w  = sinf(t * 2.5f);                  // -1..1, slow ~0.4 Hz breathing
        float fs = baseFs * (1.0f + 0.025f * w);    // gentle +/-2.5% size pulse
        unsigned a = (unsigned)(240 + 15 * w);      // narrow alpha range 225..255
        float k = 0.12f + 0.10f * w;                // subtle brightness variation

        // --- colors built from the accent only --------------------------------
        unsigned ar_ = accent & 0xFFu;              // IM_COL32 packs R in the low byte
        unsigned ag_ = (accent >> 8) & 0xFFu;
        unsigned ab_ = (accent >> 16) & 0xFFu;
        auto clamp255 = [](float v) { return v < 0.0f ? 0.0f : (v > 255.0f ? 255.0f : v); };
        // main text = accent, slightly lerped toward white for a soft built-in glow
        ImU32 mainCol = IM_COL32((int)clamp255((float)ar_ + (255.0f - (float)ar_) * k),
                                 (int)clamp255((float)ag_ + (255.0f - (float)ag_) * k),
                                 (int)clamp255((float)ab_ + (255.0f - (float)ab_) * k),
                                 (int)a);
        ImU32 edgeCol = IM_COL32(0, 0, 0, 190);     // thin crisp hairline edge
        ImU32 softCol = IM_COL32(0, 0, 0, 70);      // soft low-alpha drop shadow

        // --- dynamic layout: centered on screen.X at the pulsed size ----------
        ImFont* font = ImGui::GetFont();
        ImVec2 asz = font->CalcTextSizeA(fs, FLT_MAX, 0.0f, text);
        ImVec2 atp(floorf((screen.X - asz.x) * 0.5f), floorf(ayy));

        // --- render: soft drop, two 1px hairline passes, main text on top -----
        drawlist->AddText(font, fs, ImVec2(atp.x, floorf(atp.y + 2.0f * s)), softCol, text);
        drawlist->AddText(font, fs, ImVec2(floorf(atp.x + 1.0f * s), atp.y), edgeCol, text);
        drawlist->AddText(font, fs, ImVec2(atp.x, floorf(atp.y + 1.0f * s)), edgeCol, text);
        drawlist->AddText(font, fs, atp, mainCol, text);

        // --- contract: next Y from the base (unpulsed) height ------------------
        ImVec2 baseSz = font->CalcTextSizeA(baseFs, FLT_MAX, 0.0f, text);
        return ayy + baseSz.y + 6.0f * s;
    }

    inline void ItemScan(int playerCount, int64_t battleTime) {
        static double s_lastScan = 0.0;
        double now = ImGui::GetTime();
        bool doScan = (now - s_lastScan > 1.0);
        if (doScan) s_lastScan = now;
        if (doScan) g_intelOrder.clear();
        // Recall FSM runs hotter than the 1 Hz item scans: over+jump must be
        // caught within ~0.25s or the confirm visibly lags the landing.
        static double s_lastRecallScan = 0.0;
        bool doRecallScan = (now - s_lastRecallScan > kRecallScanSec);
        if (doRecallScan) s_lastRecallScan = now;
        // New match: battleTime rewinds. Drop recall state + fountain learn,
        // and the per-match intel rows so the panel can't carry enemies from
        // the previous match into the new one.
        static int64_t s_lastBT = 0;
        if (battleTime < s_lastBT - 1000) {
            g_recallTracks.clear();
            g_recallFsmDbg.clear();
            g_ultStates.clear();
            g_spellStates.clear();
            g_intelOrder.clear();
            s_lastScan = 0.0; // repopulate on the next frame, not a second later
            for (int i = 0; i < 8; i++) g_fountainClusters[i] = FountainVote();
            g_mirrorSeeded = false;
        }
        s_lastBT = battleTime;
        for (int i = 0; i < playerCount; i++) {
            uintptr_t p = PlayerBuffer[i];
            if (!p) continue;
            ShowPlayer_t pl = ShowPlayer_t::Read(p);
            if (!pl.isValid() || pl.m_bSameCampType() || pl.m_bDeath()) continue;
            uint32_t guid = pl.m_uGuid();
            if (guid == 0) continue;
            if (doScan && (Features::Item::ult || Features::Item::spell))
                g_intelOrder.push_back(guid);
            // Ultimate: max remaining across skill-3 and 4th-skill keys.
            // Unlock gate: player hero level (m_Level 0x1A0) must reach the
            // ult's table m_NeedLevel (4) — without it, no badge, because an
            // absent dict entry on a sub-level player otherwise reads "ready".
            if (Features::Item::ult && doScan) {
                int hid = pl.m_ID();
                Dictionary<int32_t, uintptr_t> cd = pl.m_ShowCoolDownComp().getCooldowns();
                int best = 0;
                int bestKey = 30;
                int ultNeed = -1;
                if (cd.isValid() && cd.getCount() > 0 && cd.getCount() <= 30) {
                    Dictionary<int32_t, uintptr_t>::Entry cb[30];
                    if (cd.ReadToBuffer(cb, 30)) {
                        for (int ci = 0; ci < 30; ci++) {
                            if (!cb[ci].value || cb[ci].hashCode <= 0) continue;
                            int ck = cb[ci].key;
                            if (ck != hid * 100 + 30 && ck != hid * 100 + 40) continue;
                            CoolDownData cdd = CoolDownData::Read(cb[ci].value);
                            int left = cdd.getCD(battleTime);
                            if (left > best) { best = left; bestKey = (ck == hid * 100 + 40) ? 40 : 30; }
                            // Resolve the ult's level gate from the live skill
                            // chain: scan m_Skills for the highest
                            // m_NeedLevel (>1 = ultimate-class gate). Dict
                            // cooldown keys are composite (hid*100+30/40), not
                            // skill ids, so the chain walk is the only source.
                            if (ultNeed < 0) {
                                ShowSkillCompReader uskills = pl.m_SkillComp();
                                if (uskills.valid()) {
                                    Dictionary<uint32_t, uintptr_t> sk =
                                        activeBackend().read<Dictionary<uint32_t, uintptr_t>>(
                                            uskills.thiz + ShowSkillComp_m_Skills);
                                    if (sk.isValid() && sk.count > 0 && sk.count <= 32) {
                                        Dictionary<uint32_t, uintptr_t>::Entry sb[32];
                                        if (sk.ReadToBuffer(sb, sk.count)) {
                                            for (int sj = 0; sj < sk.count; sj++) {
                                                if (!sb[sj].value) continue;
                                                int sid = uskills.skillId(sb[sj].value);
                                                if (sid <= 0) continue;
                                                int need = uskills.skillNeedLevel(sb[sj].value);
                                                if (need >= 2) { // >1 = ultimate-class gate
                                                    ultNeed = need;
                                                    break;
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
                int heroLevel = pl.m_Level();
                UltState& us = g_ultStates[guid];
                us.heroId = hid;
                us.hp = pl.m_Hp();
                us.maxHp = pl.m_HpMax() > 0 ? pl.m_HpMax() : 1;
                us.cd = best;
                us.key = bestKey;
                // Unlocked when: hero level reaches the ult's table need
                // (fallback 4 = stock MLBB ult unlock), or its CD is actually
                // running (proof of use — also covers a failed m_Level read).
                // No dict entry + sub-need level = locked (the badge bug fix).
                int effNeed = ultNeed > 0 ? ultNeed : 4;
                us.ultUnlocked = heroLevel >= effNeed || best > 0;
                us.ultNeedLevel = effNeed;
            }
            // Battle spell: summon-skill key carries its own cooldown.
            if (Features::Item::spell && doScan) {
                int hid = pl.m_ID();
                int summon = pl.m_iSummonSkillId();
                int left = 0;
                if (summon > 0) {
                    Dictionary<int32_t, uintptr_t> cd = pl.m_ShowCoolDownComp().getCooldowns();
                    if (cd.isValid() && cd.getCount() > 0 && cd.getCount() <= 30) {
                        Dictionary<int32_t, uintptr_t>::Entry cb[30];
                        if (cd.ReadToBuffer(cb, 30)) {
                            for (int ci = 0; ci < 30; ci++) {
                                if (!cb[ci].value || cb[ci].hashCode <= 0) continue;
                                if (cb[ci].key != summon) continue;
                                left = CoolDownData::Read(cb[ci].value).getCD(battleTime);
                                break;
                            }
                        }
                    }
                }
                SpellState& ss = g_spellStates[guid];
                ss.heroId = hid;
                ss.spellId = summon;
                ss.hp = pl.m_Hp();
                ss.maxHp = pl.m_HpMax() > 0 ? pl.m_HpMax() : 1;
                ss.cd = left;
            }
            // Phase 2b recall audit: emit one log per FSM transition.
            // Hotter throttle than item scans (see doRecallScan).
            if (doRecallScan) {
                ShowSkillCompReader sc = pl.m_SkillComp();
                uintptr_t cur = sc.curSkill();
                RecallFsmDbg now;
                now.curId = sc.curSkillId();
                now.skillId = sc.skillId(cur);
                now.start = sc.singStart(cur);
                now.over = sc.singOver(cur);
                now.fin = sc.finished(cur);
                RecallFsmDbg &last = g_recallFsmDbg[guid];
                bool changed = (last.curId != now.curId || last.skillId != now.skillId ||
                                last.start != now.start || last.over != now.over || last.fin != now.fin);
                bool active = (now.curId != 0 || now.skillId != 0 || now.start || now.over || now.fin);
                if (changed && (active || last.logged)) {
                    Vector3 pp = pl.m_vCachePosition();
                    LOGE("[RecallFSM] uid=%u hero=%d skill=%d cur=%u start=%d over=%d fin=%d singT=%.2f pos=(%.1f,%.1f) dead=%d t=%lld",
                         guid, pl.m_ID(), now.skillId, now.curId,
                         now.start ? 1 : 0, now.over ? 1 : 0, now.fin ? 1 : 0,
                         sc.singTime(cur), pp.X, pp.Z, pl.m_bDeath() ? 1 : 0, (long long)battleTime);
                    now.logged = true;
                }
                last = now;
                // Phase 3 recall confirm: armed FSM + fountain jump + presence.
                // Reuses this sample's FSM tuple and blob position (no new reads).
                // NOTE: ItemScan skips dead entities, so a respawned hero arrives
                // with a fresh (short) presence streak and can never confirm.
                if (Features::Minimap::recall) {
                    Vector3 rp = pl.m_vCachePosition();
                    RecallTrack &rt = g_recallTracks[guid];
                    if (!rt.hasPos || (battleTime - rt.lastSeenMs) > kRecallGapMs)
                        rt.firstSeenMs = battleTime; // new streak (first sight or after absence)
                    // Fountain consensus: mirror seed + landing votes.
                    // Ranked map is point-symmetric about world origin (world
                    // (0,0) maps to minimap center), so enemy fountain mirrors
                    // our own: (-X, -Z). Verified against observed landings
                    // (e.g. jump to (-50.1,2.1) with own base opposite).
                    // Seed carries exactly threshold weight: it qualifies
                    // immediately, but any consistent contrary landings form
                    // their own cluster and overtake it. Works on late join.
                    if (!g_mirrorSeeded && OwnBaseSet) {
                        FountainCast(-OwnBaseWorld.X, -OwnBaseWorld.Z, 3);
                        g_mirrorSeeded = true;
                    }
                    if (rt.hasPos && (battleTime - rt.lastSeenMs) > kRecallRespawnGapMs) {
                        FountainCast(rp.X, rp.Z, 1); // absence-gap reappearance = respawn
                    }
                    if (rt.hasPos) {
                        float jdx = rp.X - rt.lastPos.X;
                        float jdz = rp.Z - rt.lastPos.Z;
                        if (jdx * jdx + jdz * jdz >= kRecallJumpMin * kRecallJumpMin)
                            FountainCast(rp.X, rp.Z, 1); // any alive large jump lands somewhere
                    }
                    if (battleTime >= kRecallSpawnGraceMs) {
                        if (now.skillId == kRecallSkillId && now.start) {
                            // Rising edge only: start stays 1 for the whole ~5s
                            // channel, so re-stamping here would restart the
                            // progress bar every sample (~10-20% loop bug).
                            if (!rt.armed) {
                                LOGE("[Recall] ARM uid=%u hero=%d t=%lld", guid, pl.m_ID(), (long long)battleTime);
                                rt.armed = true;
                                rt.armedMs = battleTime;
                                rt.heroId = pl.m_ID();
                                float st = sc.singTime(cur);
                                rt.durMs = (st > 0.0f) ? (int64_t)st : 5000;
                            }
                        }
                        if (rt.armed && now.over && !rt.overSeen) {
                            rt.overSeen = true;
                            rt.overMs = battleTime;
                            LOGE("[Recall] OVER uid=%u hero=%d t=%lld", guid, pl.m_ID(), (long long)battleTime);
                        }
                        if (rt.armed && rt.overSeen) {
                            float dx = rp.X - rt.lastPos.X;
                            float dz = rp.Z - rt.lastPos.Z;
                            float dist = sqrtf(dx * dx + dz * dz);
                            int fb = FountainBest();
                            float fdist = 1e30f;
                            if (fb >= 0) {
                                float fx = rp.X - g_fountainClusters[fb].x;
                                float fz = rp.Z - g_fountainClusters[fb].z;
                                fdist = sqrtf(fx * fx + fz * fz);
                            }
                            bool inWindow = (battleTime - rt.overMs) < kRecallCorrWindowMs;
                            bool present = (battleTime - rt.firstSeenMs) >= kRecallPresenceMs;
                            if (dist >= kRecallJumpMin && fb >= 0 && fdist <= kRecallFountainR &&
                                present && inWindow) {
                                rt.indicateUntil = ImGui::GetTime() + kRecallIndicatorSec;
                                LOGE("[Recall] CONFIRMED uid=%u hero=%d jump=%.1f t=%lld",
                                     guid, pl.m_ID(), dist, (long long)battleTime);
                                rt.armed = false;
                                rt.overSeen = false;
                            } else if (!inWindow) {
                                LOGE("[Recall] CANCEL uid=%u hero=%d t=%lld", guid, pl.m_ID(), (long long)battleTime);
                                rt.armed = false;
                                rt.overSeen = false;
                            }
                        }
                        if (rt.armed && !rt.overSeen && (battleTime - rt.armedMs) > kRecallArmWindowMs) {
                            rt.armed = false; // stale arm, silent
                        }
                    }
                    rt.lastPos = rp;
                    rt.hasPos = true;
                    rt.lastSeenMs = battleTime;
                }
            }
        }
    }

    // Presentation helper (ported): one icon fit-contain + centered in a
    // fixed slot. Layout never depends on texture size.
    static inline void DrawNormalizedIcon(ImDrawList* drawlist,
                                          ImTextureID tex,
                                          float texW, float texH,
                                          const ImVec2& slotMin, const ImVec2& slotMax,
                                          float artInset,
                                          float uvInset = 0.0f,
                                          float rounding = 0.0f) {
        if (!tex) return;
        float aw = (slotMax.x - slotMin.x) - artInset * 2.0f;
        float ah = (slotMax.y - slotMin.y) - artInset * 2.0f;
        if (aw <= 0.0f || ah <= 0.0f) return;
        if (texW <= 0.0f || texH <= 0.0f) { texW = 1.0f; texH = 1.0f; }
        float fit = (aw / texW < ah / texH) ? aw / texW : ah / texH;
        float dw = texW * fit;
        float dh = texH * fit;
        ImVec2 p0(slotMin.x + artInset + (aw - dw) * 0.5f,
                  slotMin.y + artInset + (ah - dh) * 0.5f);
        ImVec2 p1(p0.x + dw, p0.y + dh);
        ImVec2 uv0(uvInset, uvInset), uv1(1.0f - uvInset, 1.0f - uvInset);
        rounding = ImMin(rounding, ImMin(dw, dh) * 0.5f);
        drawlist->AddImageRounded(tex, p0, p1, uv0, uv1, IM_COL32(255, 255, 255, 255), rounding);
    }

    // Horizontal Esp Panel row: up to five team-bar-style chips, top-right.
    // Each chip = hero face + HP bar + ultimate/spell badges, so the row reads
    // like the game's own portrait strip instead of a tall stat grid.
    inline void ItemDraw(ImDrawList* drawlist, const Vector2& screen, int64_t battleTime) {
        (void)battleTime; // no time-based flashes
        if (!Features::Item::enable) return;
        const bool showUlt = Features::Item::ult;
        const bool showSpell = Features::Item::spell;
        if (!showUlt && !showSpell) return;
        float s = g_NazgGUI.getScale();
        if (s <= 0.0f) s = 1.0f;

        struct Entry {
            uint32_t guid = 0;
            int heroId = 0;
            int hp = 1;
            int maxHp = 1;
            bool hasUlt = false;
            bool hasSpell = false;
            int ultCd = 0;
            int ultKey = 30;
            int spellId = 0;
            int spellCd = 0;
        };
        std::vector<Entry> row;
        auto consider = [&](uint32_t guid) {
            if (row.size() >= 5) return;
            for (const auto& e : row) if (e.guid == guid) return;
            auto ui = showUlt ? g_ultStates.find(guid) : g_ultStates.end();
            auto si = showSpell ? g_spellStates.find(guid) : g_spellStates.end();
            if (ui == g_ultStates.end() && si == g_spellStates.end()) return;
            Entry e;
            e.guid = guid;
            if (ui != g_ultStates.end()) {
                e.hasUlt = ui->second.ultUnlocked;
                e.heroId = ui->second.heroId;
                e.hp = ui->second.hp;
                e.maxHp = ui->second.maxHp;
                e.ultCd = ui->second.cd;
                e.ultKey = ui->second.key;
            }
            if (si != g_spellStates.end()) {
                e.hasSpell = true;
                if (e.heroId == 0) e.heroId = si->second.heroId;
                // Spell-only entries (ultimate tracking off) still need the
                // hero's HP for the face + bar.
                if (!e.hasUlt) { e.hp = si->second.hp; e.maxHp = si->second.maxHp; }
                e.spellId = si->second.spellId;
                e.spellCd = si->second.cd;
            }
            if (e.heroId <= 0) return;
            if (e.maxHp <= 0) e.maxHp = 1;
            row.push_back(e);
        };
        for (uint32_t g : g_intelOrder) consider(g);
        if (row.empty()) for (auto& kv : g_ultStates) consider(kv.first);
        if (row.empty()) for (auto& kv : g_spellStates) consider(kv.first);
        if (row.empty()) return;

        int n = (int)row.size();
        float tile = Features::Item::intel_icon_size;
        if (tile < 24.0f) tile = 24.0f;
        if (tile > 64.0f) tile = 64.0f;
        tile *= s;
        float gap = tile * 0.14f;
        float radius = tile * 0.18f;

        const float rightReserve = 160.0f * s;
        const float leftLimit = 8.0f * s;
        float avail = screen.X - rightReserve - leftLimit;
        if (avail < tile) avail = tile;
        float rowW = (float)n * tile + (float)(n - 1) * gap;
        if (rowW > avail) {
            float fit = (avail - (float)(n - 1) * gap) / (float)n;
            float minTile = 24.0f * s;
            tile = fit < minTile ? minTile : fit;
            gap = tile * 0.14f;
            radius = tile * 0.18f;
            rowW = (float)n * tile + (float)(n - 1) * gap;
        }
        float x = screen.X - rightReserve - rowW + Features::Item::intel_offset_x * s;
        float y = 6.0f * s + Features::Item::intel_offset_y * s;
        if (x < leftLimit) x = leftLimit;
        if (y < 2.0f * s) y = 2.0f * s;

        const float kIconUvInset = 0.06f;
        const float barH = 3.0f * s;
        const float barPad = 3.0f * s;
        const float badge = tile * 0.44f;
        const float badgeR = badge * 0.5f;
        const float badgeInset = tile * 0.05f;

        for (int i = 0; i < n; i++) {
            const Entry& e = row[i];
            ImVec2 mn(x + (float)i * (tile + gap), y);
            ImVec2 mx(mn.x + tile, mn.y + tile);

            drawlist->AddRectFilled(mn, mx, IM_COL32(10, 12, 16, 205), radius);

            // Hero face, inset inside the tile.
            float hsz = (tile - tile * 0.16f) / s;
            if (hsz < 8.0f) hsz = 8.0f;
            // DrawHeroIcon bails on Hp<=0; fall back to max so the face is
            // never blank while the separate bar still shows the true HP.
            int faceHp = e.hp > 0 ? e.hp : (e.maxHp > 0 ? e.maxHp : 1);
            int faceMaxHp = e.maxHp > 0 ? e.maxHp : 1;
            iconManager.DrawHeroIcon(drawlist,
                                     Vector2(mn.x + tile * 0.5f, mn.y + tile * 0.5f),
                                     e.heroId, faceHp, faceMaxHp, (int)hsz, 2.0f);

            // HP bar along the bottom edge (team-panel style).
            float hpR = e.maxHp > 0 ? (float)e.hp / (float)e.maxHp : 0.0f;
            if (hpR < 0.0f) hpR = 0.0f;
            if (hpR > 1.0f) hpR = 1.0f;
            ImU32 hpCol = hpR > 0.5f ? IM_COL32(52, 222, 115, 255)
                        : hpR > 0.25f ? IM_COL32(255, 190, 60, 255)
                                      : IM_COL32(239, 83, 83, 255);
            ImVec2 bmn(mn.x + barPad, mx.y - barH - barPad * 0.5f);
            ImVec2 bmx(mx.x - barPad, mx.y - barPad * 0.5f);
            drawlist->AddRectFilled(bmn, bmx, IM_COL32(0, 0, 0, 185), barH * 0.5f);
            if (hpR > 0.0f)
                drawlist->AddRectFilled(bmn, ImVec2(bmn.x + (bmx.x - bmn.x) * hpR, bmx.y), hpCol, barH * 0.5f);

            drawlist->AddRect(mn, mx, IM_COL32(40, 55, 80, 225), radius, 0, 1.2f * s);

            // Badges sit under the tile, like small skill chips beneath a
            // portrait, so the hero face and HP bar stay unobstructed.
            const float badgeCy = mx.y + 3.0f * s + badgeR;
            auto drawBadge = [&](ImTextureID tex, int cd, float cx) {
                ImVec2 qmn(cx - badgeR, badgeCy - badgeR);
                ImVec2 qmx(cx + badgeR, badgeCy + badgeR);
                drawlist->AddRectFilled(qmn, qmx, IM_COL32(10, 12, 16, 235), badgeR * 0.55f);
                if (tex)
                    DrawNormalizedIcon(drawlist, tex, 100.0f, 100.0f, qmn, qmx,
                                       badge * 0.10f, kIconUvInset, badgeR * 0.55f);
                if (cd > 0) {
                    drawlist->AddRectFilled(qmn, qmx, IM_COL32(0, 0, 0, 150), badgeR * 0.55f);
                    char buf[8];
                    snprintf(buf, sizeof(buf), "%d", cd);
                    float fs = badge * 0.44f;
                    ImVec2 tsz = ImGui::GetFont()->CalcTextSizeA(fs, FLT_MAX, 0.0f, buf);
                    drawlist->AddText(ImGui::GetFont(), fs,
                                      ImVec2(qmn.x + (badge - tsz.x) * 0.5f,
                                             qmn.y + (badge - tsz.y) * 0.5f),
                                      IM_COL32(255, 255, 255, 255), buf);
                } else if (tex) {
                    drawlist->AddCircleFilled(ImVec2(qmx.x - 2.0f * s, qmn.y + 2.0f * s),
                                              2.0f * s, IM_COL32(80, 220, 170, 255), 10);
                }
                drawlist->AddRect(qmn, qmx, IM_COL32(40, 55, 80, 200), badgeR * 0.55f);
            };
            if (e.hasUlt && showUlt) {
                int uskill = (e.ultKey == 40) ? 4 : 3;
                drawBadge(UltIcon::Get(e.heroId, uskill), e.ultCd,
                          mn.x + badgeInset + badgeR);
            }
            if (e.hasSpell && showSpell && e.spellId > 0) {
                drawBadge(IconManager::Get().GetSpellTexture(e.spellId), e.spellCd,
                          mx.x - badgeInset - badgeR);
            }
        }
    }

    // Minimap respawn-time filter: user picks which camps show countdowns.
    inline bool RespawnShown(int tid) {
        switch (tid) {
            case 2002: return Features::Minimap::resp_lord;
            case 2003: case 2192: return Features::Minimap::resp_turtle;
            case 2056: case 2058: return Features::Minimap::resp_lithowanderer;
            case 2004: return Features::Minimap::resp_fiend;
            case 2005: case 2012: return Features::Minimap::resp_serpent;
            case 2011: case 2013: return Features::Minimap::resp_crab;
            case 2009: return Features::Minimap::resp_rockursa;
            case 2006: return Features::Minimap::resp_lizard;
            case 2008: case 2059: return Features::Minimap::resp_crammer;
            default: return true;
        }
    }

    inline float MonsterDotRadius(int tid) {
        int v = Features::Minimap::monster_dot;
        if (v <= 0) v = 6;
        if (tid == 2004 || tid == 2005) v += 5;
        return (float)v;
    }

    inline void ApplyMonsterOffsets(int tid, Vector2& mm, bool isRespawn, const Vector2& baseMm, const Vector2& mapCenter) {
        // Mirror rule: offsets tuned on your side apply inverted on the enemy
        // side. Side test is against your fountain. Respawn X/Y apply raw on
        // both sides, never mirrored.
        float s = 1.0f;
        if (OwnBaseSet) {
            float dot = (mm.X - mapCenter.X) * (baseMm.X - mapCenter.X)
                      + (mm.Y - mapCenter.Y) * (baseMm.Y - mapCenter.Y);
            s = (dot >= 0.0f) ? 1.0f : -1.0f;
        }
        mm.X += Features::Minimap::mon_x * s;
        mm.Y += Features::Minimap::mon_y * s;
        if (isRespawn) {
            mm.X += Features::Minimap::resp_x;
            mm.Y += Features::Minimap::resp_y;
        }
        float tx = 0.0f, ty = 0.0f;
        switch (tid) {
            case 2005: case 2012:
                tx = Features::Minimap::serp_x; ty = Features::Minimap::serp_y; break;
            case 2004:
                tx = Features::Minimap::fiend_x; ty = Features::Minimap::fiend_y; break;
            case 2009:
                tx = Features::Minimap::rock_x; ty = Features::Minimap::rock_y; break;
            case 2008: case 2059:
                tx = Features::Minimap::cram_x; ty = Features::Minimap::cram_y; break;
            case 2006:
                tx = Features::Minimap::liz_x; ty = Features::Minimap::liz_y; break;
            case 2011: case 2013:
                tx = Features::Minimap::crab_x; ty = Features::Minimap::crab_y; break;
            default: break;
        }
        mm.X += tx * s;
        mm.Y += ty * s;
    }

    inline int EffMinimapX() {
        if (Features::Minimap::pos_x != 0) return Features::Minimap::pos_x;
        return Features::Minimap::position;
    }

    inline int EffMinimapY() { return Features::Minimap::pos_y; }

    Unity::Matrix GetMatrix() {
        if (!ptrs.CameraInternal) {
            if (!ptrs.BattleEntityClass) {
                ptrs.BattleEntityClass = activeBackend().read<uintptr_t>(g_Module + BattleEntity_Class);
                if (!ptrs.BattleEntityClass || ptrs.BattleEntityClass < 0x1000) {
                    ptrs.Reset(); return {};
                    return {};
                }
            }

            if (!ptrs.BattleEntityStaticFields) {
                ptrs.BattleEntityStaticFields = activeBackend().read<uintptr_t>(ptrs.BattleEntityClass + TypeInfo2StaticFields);
                if (!ptrs.BattleEntityStaticFields) {
                    ptrs.Reset(); return {};
                    return {};
                }
            }

            if (!ptrs.BattleEntityInstance) {
                ptrs.BattleEntityInstance = activeBackend().read<uintptr_t>(ptrs.BattleEntityStaticFields + BattleEntity_Instance);
                if (!ptrs.BattleEntityInstance) {
                    ptrs.Reset(); return {};
                    return {};
                }
            }

            if (!ptrs.BattleEntity_m_battlecene) {
                ptrs.BattleEntity_m_battlecene = activeBackend().read<uintptr_t>(ptrs.BattleEntityInstance + BattleEntity_m_battleScene);
                if (!ptrs.BattleEntity_m_battlecene) {
                    ptrs.Reset(); return {};
                    return {};
                }
            }

            if (!ptrs.BattleScene_m_camera) {
                ptrs.BattleScene_m_camera = activeBackend().read<uintptr_t>(ptrs.BattleEntity_m_battlecene + BattleScene_m_camera);
                if (!ptrs.BattleScene_m_camera) {
                    ptrs.Reset(); return {};
                    return {};
                }
            }

            if (!ptrs.CameraInternal) {
                ptrs.CameraInternal = activeBackend().read<uintptr_t>(ptrs.BattleScene_m_camera + Il2CppInternal);
                if (!ptrs.CameraInternal) {
                    ptrs.Reset(); return {};
                    return {};
                }
            }
        }
        return activeBackend().read<Unity::Matrix>(ptrs.CameraInternal + Camera_m_matrix);
    }

    inline void SetFieldOfView(float value) {
        if (!ptrs.CameraInternal) return;

        float v7 = activeBackend().read<float>(ptrs.CameraInternal + 340);
        if (Features::FOV::origin == 0.0f) {
            Features::FOV::origin = v7;
        }
        float addedValue = Features::FOV::origin + value;
        float v8 = fminf(addedValue, 179.0f);
        if (addedValue < 0.00001f)
            v8 = 0.00001f;
        if (v7 != v8) {
            v7 = v8;
            activeBackend().write<float>(ptrs.CameraInternal + 340, v8);
        }
        int v9 = activeBackend().read<int>(ptrs.CameraInternal + 1252);
        activeBackend().write<std::uint16_t>(ptrs.CameraInternal + 1248, static_cast<std::uint16_t>(257));
        if (v9 == 2) {
            float v10 = activeBackend().read<float>(ptrs.CameraInternal + 60) * 0.5f;
            float v11 = tanf((float)(v7 * 0.017453) * 0.5);
            std::uint64_t v12 = activeBackend().read<std::uint64_t>(ptrs.CameraInternal + 64);
            float v13 = v10 / v11;
            activeBackend().write<float>(ptrs.CameraInternal + 72, v13);
            activeBackend().write<std::uint64_t>(ptrs.CameraInternal + 2292, v12);
            float v14 = activeBackend().read<float>(ptrs.CameraInternal + 1216);
            float v16 = activeBackend().read<float>(ptrs.CameraInternal + 56);
            float v15 = activeBackend().read<float>(ptrs.CameraInternal + 60);
            int v17 = activeBackend().read<int>(ptrs.CameraInternal + 76);

            if (v16 == 0.0f || v14 == 0.0f) {
                activeBackend().write<std::uint8_t>(ptrs.CameraInternal + 1249, static_cast<std::uint8_t>(1));
                return;
            }

            float v18 = (v14 * v15) / v16;
            if (v17 == 3 && v18 > 1.0f || v17 == 2 || v17 == 4 && v18 < 1.0f) {
                float v19 = atanf(((v16 / v14) * 0.5f) / (v13 == 0.0f ? 1.0f : v13));
                float v20 = v18 * activeBackend().read<float>(ptrs.CameraInternal + 2296);
                activeBackend().write<float>(ptrs.CameraInternal + 2288, v19 * 114.59f);
                activeBackend().write<float>(ptrs.CameraInternal + 2296, v20);
            } else {
                float current2296 = activeBackend().read<float>(ptrs.CameraInternal + 2296);
                float write2292 = (v18 != 0.0f) ? ((1.0f / v18) * current2296) : current2296;
                float write2288 = atanf((v15 * 0.5f) / (v13 == 0.0f ? 1.0f : v13)) * 114.59f;
                activeBackend().write<float>(ptrs.CameraInternal + 2292, write2292);
                activeBackend().write<float>(ptrs.CameraInternal + 2288, write2288);
            }
            activeBackend().write<std::uint8_t>(ptrs.CameraInternal + 1249, static_cast<std::uint8_t>(1));
        }
    }

    inline void InitRetriButtonsOnce(const Vector2& screen) {
        static bool initialized = false;
        if (!initialized) {
            retriBtn.Init(Vector2(screen.X * 0.5f, screen.Y * 0.5f));
            if(retriBtn.radius <= 0.0f) retriBtn.setRadius(35.0f);
            retriSwitchBtn.Init(Vector2(screen.X * 0.5f, screen.Y * 0.5f));
            if(retriSwitchBtn.radius <= 0.0f) retriSwitchBtn.setRadius(35.0f);
            initialized = true;
        }
        // Update retri button position from preferences every frame (sliders)
        retriBtn.position = Vector2(
            g_Preferences.get<float>("RetriBtn_ X"),
            g_Preferences.get<float>("RetriBtn_ Y")
        );
        if (retriBtn.position.X == 0 || retriBtn.position.Y == 0) {
            retriBtn.position = Vector2(screen.X * 0.5f, screen.Y * 0.5f);
        }
        // Update switch button position from preferences every frame (sliders)
        retriSwitchBtn.position = Vector2(
            g_Preferences.get<float>("SwitchBtn_ X"),
            g_Preferences.get<float>("SwitchBtn_ Y")
        );
        if (retriSwitchBtn.position.X == 0 || retriSwitchBtn.position.Y == 0) {
            retriSwitchBtn.position = Vector2(screen.X * 0.5f, screen.Y * 0.5f);
        }
    }

    // CD anchor state: battle time of our last successful retri touch. Set by
    // TriggerRetriTouch; checked against the table base CD in ShouldTrigger.
    // battleTime resets between matches, so a stale value only ever loosens
    // (elapsed looks huge) — it can never block a real cast after a requeue.
    inline uint32_t g_retriLastCastBt = 0;

    // ---- ESP CD panel: per-skill table base-CD cache -----------------------
    // One chain walk per (skillId, level) per battle; after that only a 4-byte
    // m_level read per frame detects rank-ups. Invalidated on battleTime reset
    // (new match) so stale rows never survive a requeue.
    struct EspCdBaseRow {
        int sid = 0;
        int lvl = -1;
        int baseMs = 0;
        uintptr_t basePtr = 0;
    };
    inline EspCdBaseRow g_espCdBaseCache[64] {};
    inline uint32_t g_espCdLastBt = 0;

    inline void EspCdCacheReset() {
        for (auto& r : g_espCdBaseCache) r = EspCdBaseRow{};
        g_espCdLastBt = 0;
    }

    // skillIds: {s1, s2, s3, summon}. outBases[i] = table m_SkillColdDown ms
    // (0 = unknown -> draw falls back to the 20s window). Cache row reuse by
    // matching sid; a level mismatch re-walks the chain once.
    inline void ResolveEspCdBases(ShowSkillCompReader& skills, const int skillIds[4], int outBases[4]) {
        outBases[0] = outBases[1] = outBases[2] = outBases[3] = 0;
        if (!skills.valid()) return;
        bool need[4] = { false, false, false, false };
        for (int i = 0; i < 4; i++) {
            int sid = skillIds[i];
            if (!sid) continue;
            EspCdBaseRow* row = nullptr;
            for (auto& r : g_espCdBaseCache) {
                if (r.sid == sid) { row = &r; break; }
            }
            if (row && row->lvl >= 0 && row->basePtr) {
                int curLvl = skills.skillLevel(row->basePtr);
                if (curLvl == row->lvl) { outBases[i] = row->baseMs; continue; }
                row->lvl = -1; // rank-up: re-walk below
            }
            need[i] = true;
        }
        bool any = need[0] || need[1] || need[2] || need[3];
        if (!any) return;
        Dictionary<uint32_t, uintptr_t> sk =
            activeBackend().read<Dictionary<uint32_t, uintptr_t>>(skills.thiz + ShowSkillComp_m_Skills);
        if (!sk.isValid() || sk.count <= 0 || sk.count > 32) return;
        uint8_t walkBuf[32 * sizeof(Dictionary<uint32_t, uintptr_t>::Entry)];
        auto entries = (Dictionary<uint32_t, uintptr_t>::Entry*)walkBuf;
        if (!sk.ReadToBuffer(entries, sk.count)) return;
        for (int j = 0; j < sk.count; j++) {
            uintptr_t base = entries[j].value;
            if (!base) continue;
            int sid = skills.skillId(base);
            for (int i = 0; i < 4; i++) {
                if (!need[i] || outBases[i] || sid != skillIds[i]) continue;
                int lvl = skills.skillLevel(base);
                EspCdBaseRow* row = nullptr;
                for (auto& r : g_espCdBaseCache) {
                    if (r.sid == sid) { row = &r; break; }
                }
                if (!row) {
                    for (auto& r : g_espCdBaseCache) {
                        if (r.sid == 0) { row = &r; break; }
                    }
                }
                if (!row) continue; // cache full: skip, outBases stays 0
                uintptr_t data = skills.skillData(base);
                uintptr_t elem = skills.skillElement(data);
                int cdMs = elem ? activeBackend().read<int>(elem + CData_Skill_Element_m_SkillColdDown) : 0;
                row->sid = sid;
                row->lvl = lvl;
                row->basePtr = base;
                row->baseMs = cdMs > 0 ? cdMs : 0;
                outBases[i] = row->baseMs;
            }
        }
    }

    // battleTimeMs drives the fallback curve; liveDamage (server-table retri
    // damage) wins when nonzero. hpMargin: cast threshold above current HP —
    // high when the spell is up (fire early), ~0 when it is down (still show
    // the old exact-kill decision for menu/ESP consumers). baseCdMs is the
    // table m_SkillColdDown anchor: when we cast within the last ~90% of the
    // base CD, the spell cannot be ready no matter what the cooldown dict
    // claims — that gate fails CLOSED on stale/zeroed dict reads.
    inline bool ShouldTriggerRetriForMonster(const ShowEntity_t& monster, const ShowPlayer_t& selfPlayer,
                                             float distance, uint32_t battleTimeMs,
                                             int liveDamage = 0, bool spellReady = true,
                                             int baseCdMs = 0) {
        if (!Features::Skill::auto_retri) return false;
        if (distance > 5.85f) return false;
        if (selfPlayer.m_iSummonSkillId() != 20020) return false;
        if (monster.IsSoldier()) return false;
        if (selfPlayer.m_bDeath()) return false;

        // Table anchor: our own last cast is the ground truth that a dict read
        // cannot fake. 90% floor: with CDR the real CD is shorter than base,
        // so we only block inside the window where readiness is impossible
        // even at max CDR.
        if (baseCdMs > 0 && g_retriLastCastBt != 0) {
            uint32_t elapsed = battleTimeMs - g_retriLastCastBt;
            uint32_t floorMs = (uint32_t)baseCdMs * 9u / 10u;
            if (elapsed < floorMs) return false;
        }

        if (monster.m_ID() == 2012) return false;
        if (monster.m_ID() == 2002 && !Features::Skill::trigger_lord) return false;
        if ((monster.m_ID() == 2003 || monster.m_ID() == 2192) && !Features::Skill::trigger_turtle) return false;
        if (monster.m_ID() == 2004 && !Features::Skill::trigger_fiend) return false;
        if (monster.m_ID() == 2005 && !Features::Skill::trigger_serpent) return false;
        if (monster.m_ID() == 2006 && !Features::Skill::trigger_lizard) return false;
        if ((monster.m_ID() == 2008 || monster.m_ID() == 2059) && !Features::Skill::trigger_crammer) return false;
        if (monster.m_ID() == 2009 && !Features::Skill::trigger_rockursa) return false;
        if ((monster.m_ID() == 2011 || monster.m_ID() == 2013) && !Features::Skill::trigger_crab) return false;
        if (monster.m_ID() == 2056 && !Features::Skill::trigger_lithowanderer) return false;

        int dmg = liveDamage > 0 ? liveDamage : (int)selfPlayer.GetRetriDamage(battleTimeMs);
        // Adaptive margin: spell up -> fire as soon as HP is inside the kill
        // band minus a small safety (minion ticks / regen between read and
        // touch). Spell down -> require exact lethal, no waste.
        int hp = monster.m_Hp();
        if (spellReady && hp > dmg) {
            int margin = hp / 50; // 2% of current HP
            if (margin > 60) margin = 60;
            if (margin < 8) margin = 8;
            return hp - margin <= dmg;
        }
        return hp <= dmg;
    }

    inline void TriggerRetriTouch(const Vector2& screen, bool& outTriggered, int selfSpellCD, uint32_t battleTimeMs) {
        Vector2 touchPos = g_NazgGUI.getOrientation() == 1
            ? Vector2(screen.Y - retriBtn.position.Y, retriBtn.position.X)
            : Vector2(retriBtn.position.Y, screen.X - retriBtn.position.X);

        if (Features::Skill::retri_switch) {
            if (!Features::Skill::retri_switch_active) return;
        }
        if (selfSpellCD != 0) return;

        Touch_Down(touchPos.x, touchPos.y);
        Touch_Up();
        g_retriLastCastBt = battleTimeMs;
        outTriggered = true;
    }

    // ---- Logic factory list: all camps incl. minors, single respawn source ----
    // LogicBattleScene.Instance -> m_WildBornMgr(0x70) -> m_lFactoryList(0x38).
    struct DVec2 { double x; double z; };
    struct LogicFact_t {
        uint32_t proj = 0;
        uint32_t waitMs = 0;
        uint32_t startMs = 0;
        uint32_t monsterId = 0;
        int32_t templateId = 0;
        Vector3 pos;
        int remaining = 0;
        bool valid = false;
    };
    inline LogicFact_t LogicFacts[128] {};
    inline int LogicFactCount = 0;
    inline uintptr_t LogicFactBuf[128] {};
    inline int MonsterShowCount = 0;

    // Show-side entity type for a logic guid (-1 if not in the show list).
    // Kimmy taxonomy: 1 minion, 3 base, 4 turret, 6 clouds/props.
    inline int ShowTypeOf(uint32_t guid) {
        if (!guid) return -1;
        for (int i = 0; i < MonsterShowCount && i < MAX_MONSTER_SIZE; i++) {
            if (!MonsterPtrBuffer[i]) continue;
            if (MonsterEntityBuffer[i].m_uGuid() == guid) return MonsterEntityBuffer[i].m_iType();
        }
        return -1;
    }
    inline bool IsPropType(int t) { return t == 3 || t == 4 || t == 6; }

    inline bool ReadLogicFact(uintptr_t factPtr, uint32_t battleTime, LogicFact_t* out) {
        uint32_t wait = activeBackend().read<uint32_t>(factPtr + WildFactory_m_iWaitTime);
        uint32_t start = activeBackend().read<uint32_t>(factPtr + WildFactory_m_uStartTime);
        uint32_t mid = activeBackend().read<uint32_t>(factPtr + WildFactory_m_uMonsterId);
        if (!mid) return false;
        if (wait < 1000 || wait > 600000) return false;
        if (start == 0 || start > battleTime) return false;
        if (battleTime - start > 3600000) return false;
        out->waitMs = wait;
        out->startMs = start;
        out->monsterId = mid;
        out->proj = activeBackend().read<uint32_t>(factPtr + WildFactory_m_uProjectId);
        uintptr_t bc = activeBackend().read<uintptr_t>(factPtr + WildFactory_m_BasicConf);
        out->templateId = bc ? activeBackend().read<int32_t>(bc + WildBasicConf_m_iMonsterId) : 0;
        DVec2 bp = activeBackend().read<DVec2>(factPtr + WildFactory_m_vBornPos);
        out->pos = Vector3((float)bp.x, 0.0f, (float)bp.z);
        int64_t rem = (int64_t)wait - ((int64_t)battleTime - (int64_t)start);
        out->remaining = (rem <= 0 || rem > 600000) ? 0 : (int)((rem + 999) / 1000);
        out->valid = true;
        return true;
    }

    static void Loop(const Vector2 screen) {

        if (!AuthSession::I().IsEspAllowed()) return;
        ImDrawList *drawlist = ImGui::GetBackgroundDrawList();
        if(!drawlist) return;

        InitRetriButtonsOnce(screen);

        if (Features::Skill::auto_retri) {
            retriBtn.setColor(IM_COL32(74, 143, 227, Features::Skill::btn_alpha));
            retriBtn.setTextColor(IM_COL32(255, 255, 255, Features::Skill::btn_alpha));
            retriBtn.DrawStaticCircle(ImGui::GetBackgroundDrawList(), Vector2(g_NazgGUI.getScreenWidth(), g_NazgGUI.getScreenHeight()), Menu::T("Retri", "Retri", "Ретри"));
        }

        // Retri Switch Button
        if (Features::Skill::auto_retri && Features::Skill::retri_switch) {
            if (Features::Skill::retri_switch_active) {
                retriSwitchBtn.setColor(IM_COL32(115, 178, 255, 255));
                retriSwitchBtn.setTextColor(IM_COL32(255, 255, 255, 255));
            } else {
                retriSwitchBtn.setColor(IM_COL32(74, 143, 227, 220));
                retriSwitchBtn.setTextColor(IM_COL32(255, 255, 255, 255));
            }
            const char* switchLabel = Features::Skill::retri_switch_active ? "Active" : "Switch";
            retriSwitchBtn.DrawStaticCircle(ImGui::GetBackgroundDrawList(), Vector2(g_NazgGUI.getScreenWidth(), g_NazgGUI.getScreenHeight()), switchLabel, [](){
                Features::Skill::retri_switch_active = !Features::Skill::retri_switch_active;
            });
        }

        // Ling skill2 anchor: colored marker so the drag target is visible.
        if (!ptrs.ValidatePointers()) {
            ptrs.Reset();
        }

        if(!ptrs.LogicBattleManagerClassPtr) {
            ptrs.LogicBattleManagerClassPtr = activeBackend().read<uintptr_t>(g_Module + LogicBattleManager_Class);
            if(!ptrs.LogicBattleManagerClassPtr) {
                LOGE("LogicBattleManagerClassPtr error");
                return;
            }
        }
        
        if(!ptrs.LogicBattleManagerStaticFieldsPtr) {
            ptrs.LogicBattleManagerStaticFieldsPtr = activeBackend().read<uintptr_t>(ptrs.LogicBattleManagerClassPtr + TypeInfo2StaticFields);
            if(!ptrs.LogicBattleManagerStaticFieldsPtr) {
                LOGE("LogicBattleManagerStaticFieldsPtr error");
                return;
            }
        }
        
        if(!ptrs.LogicBattleManagerInstancePtr) {
            ptrs.LogicBattleManagerInstancePtr = activeBackend().read<uintptr_t>(ptrs.LogicBattleManagerStaticFieldsPtr + LogicBattleManager_Instance);
            if(!ptrs.LogicBattleManagerInstancePtr) {
                LOGE("LogicBattleManagerInstancePtr error");
                return;
            }
        }

        uint32_t battleTime = 0;
        if(ptrs.LogicBattleManagerInstancePtr)
            battleTime = activeBackend().read<uint32_t>(ptrs.LogicBattleManagerInstancePtr + LogicBattleManager_m_uiFrameTime);

        if(battleTime == 0) {
            // Pre-match / loading: drop intel rows so a new match starts clean.
            g_ultStates.clear();
            g_spellStates.clear();
            g_intelOrder.clear();
            ptrs.Reset();
            Features::FOV::origin = 0.0f;
            return;
        }

        // --- Respawn poll: LogicBattleScene -> WildBornMgr -> factory list ---
        // Single source for all camps. remaining = wait - (battleTime - start).
        // Runs when the minimap (countdown digits consumer) is on.
        if (Features::Minimap::enable)
        {
            LogicFactCount = 0;

            // Logic factory list: all camps including minors.
            {
                uintptr_t lcls = activeBackend().read<uintptr_t>(g_Module + LogicBattleScene_Class);
                if (lcls && lcls >= 0x1000) {
                    uintptr_t lsf = activeBackend().read<uintptr_t>(lcls + TypeInfo2StaticFields);
                    uintptr_t linst = lsf ? activeBackend().read<uintptr_t>(lsf + LogicBattleScene_Instance) : 0;
                    uintptr_t bornMgr = linst ? activeBackend().read<uintptr_t>(linst + LogicBattleScene_m_WildBornMgr) : 0;
                    uintptr_t flist = bornMgr ? activeBackend().read<uintptr_t>(bornMgr + LogicWildBornMgr_m_lFactoryList) : 0;
                    if (flist) {
                        List<uintptr_t> fl = activeBackend().read<List<uintptr_t>>(flist);
                        int fsz = fl.getSize();
                        if (fsz > 0 && fsz <= 200) {
                            int n = fsz > 128 ? 128 : fsz;
                            memset(LogicFactBuf, 0, sizeof(LogicFactBuf));
                            if (fl.ReadToBuffer(LogicFactBuf, n)) {
                                for (int j = 0; j < n && LogicFactCount < 128; j++) {
                                    if (!LogicFactBuf[j]) continue;
                                    LogicFact_t lf;
                                    if (ReadLogicFact(LogicFactBuf[j], battleTime, &lf)) {
                                        // Same-camp duplicates (parent + kids): keep longest.
                                        bool merged = false;
                                        for (int m = 0; m < LogicFactCount; m++) {
                                            if (Vector3::Distance(LogicFacts[m].pos, lf.pos) < 4.0f) {
                                                merged = true;
                                                if (lf.remaining > LogicFacts[m].remaining) LogicFacts[m] = lf;
                                                break;
                                            }
                                        }
                                        if (!merged) LogicFacts[LogicFactCount++] = lf;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }

        if(!ptrs.BattleManagerClass) {
            ptrs.BattleManagerClass = activeBackend().read<uintptr_t>(g_Module + BattleManager_Class);
            if(!ptrs.BattleManagerClass) {
                LOGE("BattleManagerClass error");
                return;
            }
        }
        
        if(!ptrs.BattleManagerStaticFields) {
            ptrs.BattleManagerStaticFields = activeBackend().read<uintptr_t>(ptrs.BattleManagerClass + TypeInfo2StaticFields);
            if(!ptrs.BattleManagerStaticFields) {
                LOGE("BattleManagerStaticFields error");
                return;
            }
        }

        if(!ptrs.BattleManagerInstance) {
            ptrs.BattleManagerInstance = activeBackend().read<uintptr_t>(ptrs.BattleManagerStaticFields + BattleManager_Instance);
            if(!ptrs.BattleManagerInstance) {
                LOGE("BattleManagerInstance error");
                return;
            }
        }
        
        BattleManager_t battleManager = BattleManager_t::Read(ptrs.BattleManagerInstance);
        if(!battleManager.blob.valid){
            LOGE("battleManager error");
            return;
        }

        if(!battleManager.m_LocalPlayerShow()) {
            ptrs.Reset();
            return;
        }

        ShowPlayer_t selfPlayer = ShowPlayer_t::Read(battleManager.m_LocalPlayerShow());
        if(!selfPlayer.isValid()) {
            LOGE("selfPlayer error");
            memset(SelfCoolDownBuffer, 0, sizeof(SelfCoolDownBuffer));
            return;
        }

        // Minimap rotation for neutral camps: enemy hero dots are verified correct
        // with their own camp angle, so monsters use the same (anti-viewer) angle.
        // Passing a neutral camp value picks the 180°-mirrored branch instead.
        int mapCamp = (selfPlayer.m_EntityCampType() == 2) ? 1 : 2;
        // Own-side anchor: your fountain object (deterministic, no timing window).
        if (battleTime < LastMapBt) OwnBaseSet = false;
        LastMapBt = battleTime;
        if (!OwnBaseSet && ptrs.BattleManagerInstance) {
            uintptr_t fA = activeBackend().read<uintptr_t>(ptrs.BattleManagerInstance + BattleManager_m_campAFountain);
            uintptr_t fB = activeBackend().read<uintptr_t>(ptrs.BattleManagerInstance + BattleManager_m_campBFountain);
            uintptr_t ownF = 0;
            if (fA && activeBackend().read<int>(fA + ShowEntity_m_EntityCampType) == selfPlayer.m_EntityCampType()) ownF = fA;
            else if (fB && activeBackend().read<int>(fB + ShowEntity_m_EntityCampType) == selfPlayer.m_EntityCampType()) ownF = fB;
            if (ownF) {
                OwnBaseWorld = activeBackend().read<Vector3>(ownF + ShowEntity_m_vCachePosition);
                OwnBaseSet = true;
            }
        }
        // Fallback: spawn position while heroes leave the fountain.
        if (!OwnBaseSet && battleTime > 1000 && battleTime < 12000) {
            OwnBaseWorld = selfPlayer.m_vCachePosition();
            OwnBaseSet = true;
        }
        Vector2 mapCenter((float)EffMinimapX() + Features::Minimap::size / 2.0f, (float)EffMinimapY() + Features::Minimap::size / 2.0f);
        Vector2 baseMm = OwnBaseSet
            ? Draw::Utils::WorldToMinimap(mapCamp, OwnBaseWorld, Features::Minimap::size, EffMinimapX(), EffMinimapY())
            : mapCenter;

        Unity::Matrix p_Matrix = GetMatrix();

        static float currentSmoothFov = 0.0f;
        float targetFov = (float)Features::FOV::target;
        float lerpSpeed = 4.0f * ImGui::GetIO().DeltaTime;
        if (lerpSpeed > 1.0f) lerpSpeed = 1.0f;
        currentSmoothFov += (targetFov - currentSmoothFov) * lerpSpeed;
        if (currentSmoothFov > 0.1f) {
            SetFieldOfView(currentSmoothFov);
        } else if (currentSmoothFov <= 0.1f && Features::FOV::origin > 0.0f && Features::FOV::target == 0) {
            SetFieldOfView(0.0f);
            currentSmoothFov = 0.0f;
            Features::FOV::origin = 0.0f;
        }

        Vector2 selfScreenPos;
        bool selfOnScreen = WorldToScreen(p_Matrix, screen, selfPlayer.m_vCachePosition(), selfScreenPos);

        Dictionary<int32_t, uintptr_t> selfCooldowns = selfPlayer.m_ShowCoolDownComp().getCooldowns();
        int selfSpellCD = 0;
        int retriDamageVal = 0;
        int retriBaseCdMs = 0;
        {
            const int summonId = selfPlayer.m_iSummonSkillId();
            ShowSkillCompReader selfSkills = selfPlayer.m_SkillComp();
            // Live damage source: walk m_Skills once, match by m_skillId, read
            // the server-table damage via SkillRef -> CData_Skill_Element.
            // m_SkillColdDown from the same element is the CD anchor for the
            // fail-closed gate in ShouldTriggerRetriForMonster.
            if (selfSkills.valid()) {
                Dictionary<uint32_t, uintptr_t> skills =
                    activeBackend().read<Dictionary<uint32_t, uintptr_t>>(
                        selfSkills.thiz + ShowSkillComp_m_Skills);
                // Buffer is the 30-slot SelfCoolDownBuffer: cap the walk at
                // 30 entries, matching every other consumer of this buffer.
                if (skills.isValid() && skills.count > 0 && skills.count <= 30) {
                    auto entriesBuf = (Dictionary<uint32_t, uintptr_t>::Entry*)SelfCoolDownBuffer;
                    if (skills.ReadToBuffer(entriesBuf, skills.count)) {
                        for (int j = 0; j < skills.count; j++) {
                            uintptr_t base = entriesBuf[j].value;
                            if (!base) continue;
                            if (selfSkills.skillId(base) != summonId) continue;
                            uintptr_t data = selfSkills.skillData(base);
                            uintptr_t elem = selfSkills.skillElement(data);
                            if (elem) {
                                int v0 = activeBackend().read<int>(elem + CData_Skill_Element_m_Value0);
                                int v1 = activeBackend().read<int>(elem + CData_Skill_Element_m_Value1);
                                if (v0 > 0) {
                                    uint32_t minutes = battleTime / 60000u;
                                    int dmg = v0 + (int)(((int64_t)v1 * minutes) / 1000);
                                    if (dmg > 0) retriDamageVal = dmg;
                                }
                                int cdMs = activeBackend().read<int>(elem + CData_Skill_Element_m_SkillColdDown);
                                if (cdMs > 0) retriBaseCdMs = cdMs;
                            }
                            break;
                        }
                    }
                }
            }
            if (selfCooldowns.ReadToBuffer(SelfCoolDownBuffer, 30)) {
                for(int j = 0; j < 30; j++) {
                    Dictionary<int32_t, uintptr_t>::Entry entry = SelfCoolDownBuffer[j];
                    if(entry.key == summonId) {
                        if(entry.value) {
                            selfSpellCD = CoolDownData::Read(entry.value).getCD(battleTime);
                            break;
                        }
                    }
                }
            }
        }
        if (retriDamageVal <= 0)
            retriDamageVal = (int)selfPlayer.GetRetriDamage(battleTime);

        if(!activeBackend().read(battleManager.m_ShowPlayers(), (void *) &players, sizeof(List<uintptr_t>))) {
            LOGE("players error: 0x%llX", battleManager.m_ShowPlayers());
            ptrs.Reset();
            return;
        }

        int playerCount = players.getSize() <= MAX_PLAYER_SIZE ? players.getSize() : MAX_PLAYER_SIZE;
        players.ReadToBuffer(PlayerBuffer, playerCount);
        bool enemyNear = false;
        // Self Visible Check: cache own bush state once per frame.
        const bool svActive = Features::ESP::esp_self_visible && !selfPlayer.m_bDeath();
        const int svSelfGrass = svActive ? selfPlayer.m_iGrassId() : 0;
        const bool svSelfGrassSeen = svActive ? selfPlayer.m_bCanBeSeenInGrass() : false;
        int svViewerCount = 0;
        // Tracking-mark reveal (Harley/Novaria-type): m_skillEyeList is the
        // game's own skill-vision list — non-empty = revealed out of EyeRange,
        // even inside bush.
        uintptr_t svEyeAddr = svActive ? selfPlayer.m_skillEyeList() : 0;
        bool svMarked = svActive && SvSkillEyeMarked(svEyeAddr);
        // Selena Abyssal Trap: remember the enemy Selena guid so the monster
        // loop can match her summons (traps) by stable owner guid.
        // Selena hero id = 63 (kHeroNames index = id). New match clears traps.
        if (battleTime < g_selenaLastBt) {
            for (int ti = 0; ti < 16; ti++) g_selenaTraps[ti] = SelenaTrap{};
            for (int ti = 0; ti < 16; ti++) g_diggieAlarmBombs[ti] = DiggieAlarmBomb{};
            for (int ti = 0; ti < 4; ti++) g_selenaArrows[ti] = SelenaArrow{};
            for (int ti = 0; ti < 4; ti++) g_moskovSpears[ti] = LineProjectile{};
            for (int ti = 0; ti < 4; ti++) g_novariaShots[ti] = LineProjectile{};
            EspCdCacheReset();
            for (int ti = 0; ti < 4; ti++) g_selenaGuids[ti] = 0;
            g_selenaGuidN = 0;
        }
        g_selenaLastBt = battleTime;
        const bool selActive = Features::ESP::selena_trap_map || Features::ESP::selena_trap_minimap ||
                               Features::ESP::selena_arrow_map || Features::ESP::selena_arrow_minimap;
        const bool diggieBombActive = Features::ESP::diggie_alarm_bomb_alert;
        const bool moskovActive = Features::ESP::moskov_ultimate_map || Features::ESP::moskov_ultimate_minimap;
        const bool novariaActive = Features::ESP::novaria_skill2_map || Features::ESP::novaria_skill2_minimap;
        for (int i = 0; i < playerCount; i++) {

            uintptr_t playerPtr = PlayerBuffer[i];
            if(!playerPtr) continue;

            ShowPlayer_t player = ShowPlayer_t::Read(playerPtr);
            if(!player.isValid()) continue;

            // Selena Abyssal Trap owner: ANY Selena (id 63), any camp, alive or
            // dead — before the death/same-camp skips so own-team Selena works
            // for practice-mode testing and traps keep matching while she is dead.
            if (selActive && player.m_ID() == 63) {
                uint32_t sguid = player.m_uGuid();
                SelenaGuidAdd(sguid);
                SelenaNotePos(sguid, player.m_vCachePosition());
                // Source B: Selena's OWN summons list (ShowEntity+0x170,
                // List<ShowSummons>, in-range of ShowEntity__size 0x900).
                // Membership in this list IS the ownership proof — store
                // directly, no owner-guid match needed.
                uintptr_t listPtr = activeBackend().read<uintptr_t>(
                    playerPtr + ShowEntity_m_listSummons);
                if (listPtr != 0) {
                    List<uintptr_t> selList;
                    if (activeBackend().read(listPtr, (void*)&selList, sizeof(List<uintptr_t>))) {
                        int lsz = selList.getSize();
                        int ln = lsz <= 16 ? lsz : 16;
                        uintptr_t lbuf[16] {};
                        if (ln > 0 && selList.ReadToBuffer(lbuf, ln)) {
                            for (int li = 0; li < ln; li++) {
                                uintptr_t ent = lbuf[li];
                                if (!ent) continue;
                                if (activeBackend().read<bool>(ent + ShowEntity_m_bDeath)) continue;
                                uint32_t lg = activeBackend().read<uint32_t>(
                                    ent + ShowEntity_m_uGuid);
                                Vector3 lp = activeBackend().read<Vector3>(
                                    ent + ShowEntity_m_vCachePosition);
                                if (lg == 0) continue;
                                int eid = activeBackend().read<int>(
                                    ent + ShowEntity_m_ID);
                                SelenaTrapUpsert(lg, lp, eid);
                                if (eid == 632021) {
                                    // Arrow cross-source (no worldSeen stamp
                                    // here — release is proven by source A).
                                    Vector3 arrDir = activeBackend().read<Vector3>(
                                        ent + ShowSummons__vecDir);
                                    SelenaArrowUpsert(lg, lp, arrDir);
                                }
                            }
                        }
                    }
                }
            }

            // Novaria (hero id 119): the same sphere exists while recalling
            // and after firing. Owner-list membership gives us the owner
            // position needed to accept only motion that travels away from her.
            if (novariaActive && player.m_ID() == 119) {
                Vector3 ownerPos = player.m_vCachePosition();
                uintptr_t listPtr = activeBackend().read<uintptr_t>(
                    playerPtr + ShowEntity_m_listSummons);
                if (listPtr != 0) {
                    List<uintptr_t> novariaList;
                    if (activeBackend().read(listPtr, (void*)&novariaList, sizeof(List<uintptr_t>))) {
                        int count = novariaList.getSize();
                        int n = count <= 16 ? count : 16;
                        uintptr_t entries[16] {};
                        if (n > 0 && novariaList.ReadToBuffer(entries, n)) {
                            for (int ni = 0; ni < n; ni++) {
                                uintptr_t ent = entries[ni];
                                if (!ent || activeBackend().read<bool>(ent + ShowEntity_m_bDeath)) continue;
                                if (activeBackend().read<int>(ent + ShowEntity_m_ID) != 1192001) continue;
                                uint32_t guid = activeBackend().read<uint32_t>(ent + ShowEntity_m_uGuid);
                                Vector3 pos = activeBackend().read<Vector3>(ent + ShowEntity_m_vCachePosition);
                                Vector3 dir = activeBackend().read<Vector3>(ent + ShowSummons__vecDir);
                                LineProjectile* shot = LineProjectileUpsert(g_novariaShots, 4, guid, pos, dir);
                                if (!shot) continue;
                                float dx = shot->dir.X, dz = shot->dir.Z;
                                float dl = sqrtf(dx * dx + dz * dz);
                                float ox = pos.X - ownerPos.X, oz = pos.Z - ownerPos.Z;
                                float ol = sqrtf(ox * ox + oz * oz);
                                if (dl > 0.05f && ol > 0.5f && ((dx * ox + dz * oz) / (dl * ol)) > 0.35f)
                                    shot->released = true;
                            }
                        }
                    }
                }
            }

            if (player.m_bDeath()) continue;
            if (player.m_bSameCampType()) continue;

            float enemyDist = Vector3::Distance(selfPlayer.m_vCachePosition(), player.m_vCachePosition());
            if (Features::Skill::retri_near_enemy && enemyDist <= Features::Skill::retri_enemy_distance)
                enemyNear = true;

            // Self Visible Check: an alive enemy sees us when we are inside its
            // vision radius. Bush hides us unless the game flags us revealed
            // (m_bCanBeSeenInGrass).
            if (svActive && !player.m_bDeath()) {
                bool hidden = svSelfGrass > 0 && !svSelfGrassSeen;
                if (!hidden) {
                    double eye = player.m_EyeRange();
                    if (eye <= 0.0) eye = 11.5; // EyeRange read fail: avg hero vision
                    if (enemyDist <= (float)eye) svViewerCount++;
                }
            }

            Dictionary<int32_t, uintptr_t> p_Cooldowns = player.m_ShowCoolDownComp().getCooldowns();

            int playersCD[4] { 0 };
            int playersCdRemMs[4] { 0 };
            const int skillKeys[4] = {
                player.m_ID() * 100 + 10,
                player.m_ID() * 100 + 20,
                player.m_ID() * 100 + 30,
                player.m_iSummonSkillId()
            };
            if(p_Cooldowns.ReadToBuffer(CoolDownBuffer, 30)) {
                for(int j = 0; j < 30; j++) {
                    Dictionary<int32_t, uintptr_t>::Entry entry = CoolDownBuffer[j];
                    if(!entry.value) continue;
                    for(int s = 0; s < 4; s++) {
                        if(entry.key == skillKeys[s]) {
                            playersCdRemMs[s] = CoolDownData::Read(entry.value).remainingMs(battleTime);
                            playersCD[s] = playersCdRemMs[s] / 1000;
                            break;
                        }
                    }
                }
            }
            
            Vector2 playerRootPos;
            Vector2 playerHeadPos;
            Vector3 playerHeadPos3D(player.m_vCachePosition().X, player.m_vCachePosition().Y + 1.6f, player.m_vCachePosition().Z);
            
            // Master anchor for all ESP elements to prevent jitter
            bool onScreen = WorldToScreen(p_Matrix, screen, player.m_vCachePosition(), playerRootPos);
            onScreen = WorldToScreen(p_Matrix, screen, playerHeadPos3D, playerHeadPos) && onScreen;
            
            if(onScreen) {
                // Fix perspective drift: Force Root and Head to share the same Center X.
                // This prevents the name/skills from sliding relative to the box when the target moves.
                playerRootPos.X = playerHeadPos.X;

                // Snap to integer grid to eliminate sub-pixel shimmering
                playerRootPos.X = (int)playerRootPos.X;
                playerRootPos.Y = (int)playerRootPos.Y;
                playerHeadPos.X = (int)playerHeadPos.X;
                playerHeadPos.Y = (int)playerHeadPos.Y;

                if(Features::ESP::esp_line && selfOnScreen) {
                    Draw::Line(drawlist, selfScreenPos, playerRootPos, Draw::EspEdge(), 4.0f);
                    Draw::Line(drawlist, selfScreenPos, playerRootPos, Draw::EspAccent(), 2.0f);
                }

                if(Features::ESP::esp_box) {
                    Draw::CornerBox(drawlist, playerHeadPos, playerRootPos, Draw::EspEdge(), 5.0f);
                    Draw::CornerBox(drawlist, playerHeadPos, playerRootPos, Draw::EspAccent(), 2.0f);
                }
                if (enemyNear) {
                    Draw::CornerBox(drawlist, playerHeadPos, playerRootPos, IM_COL32(0, 0, 0, 180), 5.0f);
                    Draw::CornerBox(drawlist, playerHeadPos, playerRootPos, IM_COL32(255, 0, 0, 255), 3.0f);
                }

                if(Features::ESP::esp_health) {
                    Draw::HP(drawlist, playerRootPos, playerHeadPos, player.m_Hp(), player.m_HpMax());
                }

                if(Features::ESP::esp_heroName) {
                    Draw::TextOutlined(drawlist, playerRootPos, player.getName(), 24.0f, IM_COL32_WHITE);
                }

                if(Features::ESP::esp_360_alert && Draw::Utils::isOutsideScreen(playerRootPos, screen)) {
                    iconManager.DrawHeroIcon(drawlist, Draw::Utils::PushToScreenBorder(selfScreenPos, playerRootPos, screen), player.m_ID(), player.m_Hp(), player.m_HpMax(), 50.0f);
                }

                if(Features::ESP::esp_cooldown) {
                    ShowSkillCompReader pSkills = player.m_SkillComp();
                    int playersCDBase[4] { 0 };
                    ResolveEspCdBases(pSkills, skillKeys, playersCDBase);
                    Draw::DrawSkillCooldowns(drawlist, Vector2((float)playerRootPos.x, playerRootPos.y + (30.0f)),
                                             playersCD, playersCdRemMs, playersCDBase, 4);
                }

            }

            if(Features::Minimap::enable) {
                int p_CampType = player.m_EntityCampType();
                int p_MapSize = Features::Minimap::size;
                Vector2 p_MapPos = Draw::Utils::WorldToMinimap(p_CampType, player.m_vCachePosition(), p_MapSize, EffMinimapX(), EffMinimapY());
                int heroIconSz = Features::Minimap::icon_size > 0 ? Features::Minimap::icon_size : 25;
                iconManager.DrawHeroIcon(drawlist, p_MapPos, player.m_ID(), player.m_Hp(), player.m_HpMax(), heroIconSz, 2.5f);
                // Recall indicators: rainbow ring while channeling, teal ring
                // on confirm (transition-triggered, auto-expiry).
                if (Features::Minimap::recall) {
                    auto rit = g_recallTracks.find(player.m_uGuid());
                    if (rit != g_recallTracks.end()) {
                        const RecallTrack& rrt = rit->second;
                        float rr = (float)heroIconSz * 0.5f + 4.0f * g_NazgGUI.getScale();
                        ImVec2 rc(p_MapPos.X, p_MapPos.Y);
                        bool channeling = rrt.armed && !rrt.overSeen &&
                                          (int64_t)battleTime >= rrt.armedMs &&
                                          (int64_t)battleTime < rrt.armedMs + rrt.durMs + 2000;
                        if (channeling) {
                            float hue = fmodf((float)ImGui::GetTime() * 0.35f, 1.0f);
                            float cr, cg, cb;
                            ImGui::ColorConvertHSVtoRGB(hue, 1.0f, 1.0f, cr, cg, cb);
                            ImU32 rainbow = IM_COL32((int)(cr * 255.0f), (int)(cg * 255.0f),
                                                     (int)(cb * 255.0f), 255);
                            float ro = rr + 3.0f * g_NazgGUI.getScale();
                            // Soft outer glow + thick core ring: readable at small map sizes.
                            drawlist->AddCircle(rc, ro + 5.0f * g_NazgGUI.getScale(),
                                                rainbow & 0x50FFFFFF, 40, 6.0f);
                            drawlist->AddCircle(rc, ro, rainbow, 40, 4.0f);
                        } else if (ImGui::GetTime() < rrt.indicateUntil) {
                            float pulse = 0.6f + 0.4f * sinf((float)ImGui::GetTime() * 6.0f);
                            drawlist->AddCircle(rc, rr,
                                                IM_COL32(80, 220, 170, (int)(200 * pulse)), 32, 2.0f);
                        }
                    }
                }
                if (Features::Minimap::show_ids)
                    MiniIdText(drawlist, p_MapPos, player.m_ID());
                // Equip + cooldown discovery.
                if (Features::Minimap::show_ids) {
                    static double s_eqT = 0.0;
                    double nowEq = ImGui::GetTime();
                    if (nowEq - s_eqT > 5.0) {
                        s_eqT = nowEq;
                        char ebuf[256] = {0};
                        int eo = 0;
                        uintptr_t ec = player.m_EquipComp();
                        if (ec) {
                            uintptr_t eqPtr = activeBackend().read<uintptr_t>(ec + 0x20);
                            uintptr_t utPtr = activeBackend().read<uintptr_t>(ec + 0x30);
                            Dictionary<int, int> eq;
                            Dictionary<int, uint32_t> ut;
                            if (eqPtr) eq = activeBackend().read<Dictionary<int, int>>(eqPtr);
                            if (utPtr) ut = activeBackend().read<Dictionary<int, uint32_t>>(utPtr);
                            if (eq.isValid() && eq.getCount() > 0 && eq.getCount() <= 16) {
                                Dictionary<int, int>::Entry eb[16];
                                if (eq.ReadToBuffer(eb, 16)) {
                                    for (int ei = 0; ei < 16 && eo < 160; ei++) {
                                        if (eb[ei].hashCode <= 0) continue;
                                        uint32_t t = ut.isValid() ? ut.getValueByKey(eb[ei].value) : 0;
                                        eo += snprintf(ebuf + eo, sizeof(ebuf) - eo, " %d(x%d,t%u)",
                                                       eb[ei].key, eb[ei].value, t);
                                    }
                                }
                            }
                        }
                        char cbuf[256] = {0};
                        int co = 0;
                        Dictionary<int32_t, uintptr_t> cd = player.m_ShowCoolDownComp().getCooldowns();
                        if (cd.isValid() && cd.getCount() > 0 && cd.getCount() <= 30) {
                            Dictionary<int32_t, uintptr_t>::Entry cb[30];
                            if (cd.ReadToBuffer(cb, 30)) {
                                for (int ci = 0; ci < 30 && co < 160; ci++) {
                                    if (!cb[ci].value || cb[ci].hashCode <= 0) continue;
                                    int left = CoolDownData::Read(cb[ci].value).getCD(battleTime);
                                    co += snprintf(cbuf + co, sizeof(cbuf) - co, " %d:%ds",
                                                   cb[ci].key, left);
                                }
                            }
                        }
                    }
                }
            }

        }

        // Self Visible Check readout moved below the monster loop so the
        // count includes minion + tower viewers (see SV_READOUT below).

        if(!Features::Minimap::hide_border)
            drawlist->AddRect(ImVec2((float) EffMinimapX(), (float) EffMinimapY()), ImVec2((float) EffMinimapX() + (float) Features::Minimap::size, (float) EffMinimapY() + (float) Features::Minimap::size), IM_COL32(255, 255, 255, 255));

        if(!activeBackend().read(battleManager.m_ShowMonsters(), (void *) &monsters, sizeof(List<uintptr_t>))) {
            LOGE("monsters error");
            return;
        }
        
        int monsterCount = monsters.getSize() <= MAX_MONSTER_SIZE ? monsters.getSize() : MAX_MONSTER_SIZE;
        MonsterShowCount = monsterCount;
        if (monsterCount > 0) {
            activeBackend().read(monsters.get() + 0x20, MonsterPtrBuffer, sizeof(uintptr_t) * monsterCount);
            for (int i = 0; i < monsterCount; i++) {
                if (!MonsterPtrBuffer[i]) continue;
                MonsterEntityBuffer[i] = ShowEntity_t::Read(MonsterPtrBuffer[i]);
            }
        }

        bool retriTriggered = false;
        int warnStack = 0;
        float alertScale = Features::ESP::creep_alert_size;
        if (alertScale <= 0.0f) alertScale = 1.0f;
        for (int i = 0; i < monsterCount; i++) {
            uintptr_t monsterPtr = MonsterPtrBuffer[i];
            if(!monsterPtr) continue;

            const ShowEntity_t& monster = MonsterEntityBuffer[i];

            if(monster.m_bDeath()) continue;

            // Debug ids for every entity (even ignored ones) to build ignore lists.
            if (Features::Minimap::enable && Features::Minimap::show_ids) {
                Vector2 idmm = Draw::Utils::WorldToMinimap(mapCamp, monster.m_vCachePosition(), Features::Minimap::size, EffMinimapX(), EffMinimapY());
                MiniIdText(drawlist, idmm, monster.m_ID());
            }

            // Selena Abyssal Trap scan (source A): traps also appear in
            // m_ShowMonsters, but their m_uOwnerGuid is 0 (proven live) —
            // identity is the template id 631001. Cross-check path; source B
            // (Selena's own m_listSummons) is primary. Runs before the
            // real-monster filter below (summons would be skipped there).
            if (selActive && !monster.m_bDeath()) {
                if (monster.IsSummons()) {
                    uint32_t guid = monster.m_uGuid();
                    if (monster.m_ID() == 631001) {
                        SelenaTrapUpsert(guid, monster.m_vCachePosition(), 631001);
                        SelenaTrapNoteWorld(guid);
                    } else if (monster.m_ID() == 632021) {
                        // Abyssal Arrow in flight: world sighting = release.
                        Vector3 arrDir = activeBackend().read<Vector3>(
                            monsterPtr + ShowSummons__vecDir);
                        SelenaArrowUpsert(guid, monster.m_vCachePosition(), arrDir);
                        SelenaArrowNoteWorld(guid);
                    }
                }
            }

            if (diggieBombActive && !monster.m_bDeath() && monster.IsSummons() &&
                monster.m_ID() == 481001) {
                uint32_t guid = monster.m_uGuid();
                if (DiggieAlarmBombUpsert(guid, monster.m_vCachePosition()))
                    DiggieAlarmBombNoteWorld(guid);
            }

            if (moskovActive && !monster.m_bDeath() && monster.IsSummons() &&
                monster.m_ID() == 313600) {
                uint32_t guid = monster.m_uGuid();
                Vector3 dir = activeBackend().read<Vector3>(
                    monsterPtr + ShowSummons__vecDir);
                LineProjectile* spear = LineProjectileUpsert(g_moskovSpears, 4, guid,
                                                               monster.m_vCachePosition(), dir);
                if (spear) {
                    spear->released = true;
                    LineProjectileNoteWorld(g_moskovSpears, 4, guid);
                }
            }

            if (novariaActive && !monster.m_bDeath() && monster.IsSummons() &&
                monster.m_ID() == 1192001) {
                uint32_t guid = monster.m_uGuid();
                Vector3 dir = activeBackend().read<Vector3>(
                    monsterPtr + ShowSummons__vecDir);
                if (LineProjectileUpsert(g_novariaShots, 4, guid, monster.m_vCachePosition(), dir))
                    LineProjectileNoteWorld(g_novariaShots, 4, guid);
            }

            // Self Visible Check: enemy minions + towers reveal you on the
            // minimap the same way heroes do. Bush still hides unless flagged.
            if (svActive && !monster.m_bDeath() && !monster.m_bSameCampType()) {
                bool isMinion = monster.IsSoldier();
                if (isMinion || SvIsTowerViewer(monster)) {
                    bool hidden = svSelfGrass > 0 && !svSelfGrassSeen;
                    if (!hidden) {
                        double eye = monster.m_EyeRange();
                        if (eye <= 0.0) eye = isMinion ? 10.0 : 10.5;
                        float md = Vector3::Distance(selfPlayer.m_vCachePosition(),
                                                     monster.m_vCachePosition());
                        if (md <= (float)eye) svViewerCount++;
                    }
                }
            }

            if((!monster.isRealMonster() && !monster.IsSoldier()) || monster.m_bSameCampType())
                continue;

            // Minimap dot ESP: monsters by camp color, minions red (donor style).
            if (Features::Minimap::enable && Features::Minimap::monsters && !MiniDotIgnored(monster)) {
                if (monster.isRealMonster()) {
                    ImU32 mc = MonsterMinimapColor(monster.m_ID());
                    if (mc) {
                        Vector2 mm = Draw::Utils::WorldToMinimap(mapCamp, monster.m_vCachePosition(), Features::Minimap::size, EffMinimapX(), EffMinimapY());
                        ApplyMonsterOffsets(monster.m_ID(), mm, false, baseMm, mapCenter);
                        DrawMinimapDot(drawlist, mm, mc, MonsterDotRadius(monster.m_ID()));
                    }
                } else if (monster.IsSoldier() && Features::Minimap::minions_dot) {
                    Vector2 mm = Draw::Utils::WorldToMinimap(mapCamp, monster.m_vCachePosition(), Features::Minimap::size, EffMinimapX(), EffMinimapY());
                    DrawMinimapDot(drawlist, mm, IM_COL32(255, 0, 0, 255), MonsterDotRadius(0));
                }
            }

            Vector2 monsterPos;
            if(!WorldToScreen(p_Matrix, g_NazgGUI.getScreen(), monster.m_vCachePosition(), monsterPos)) continue;
            monsterPos.X = (int)monsterPos.X;
            monsterPos.Y = (int)monsterPos.Y;
            float monsterDistance = Vector3::Distance(selfPlayer.m_vCachePosition(), monster.m_vCachePosition());

            // Ported monster callout UI (EXTERNAL-MLBB DrawMonster).
            // Ground ring + monster icon excluded by request.
            {
                float ms = g_NazgGUI.getScale();
                if (ms <= 0.0f) ms = 1.0f;
                bool isMinion = monster.IsSoldier();

                if (isMinion && Features::ESP::esp_minions) {
                    float radius = 10.0f * ms;
                    ImVec2 c((float)monsterPos.X, (float)monsterPos.Y);
                    drawlist->AddCircleFilled(c, radius, IM_COL32(239, 83, 83, 200), 12);
                    drawlist->AddCircle(c, radius, IM_COL32(0, 0, 0, 255), 12, 1.0f);
                }

                bool showN = Features::ESP::esp_creepName;
                bool showH = Features::ESP::esp_creepHPText;
                if ((monster.isRealMonster() || isMinion) && (showN || showH)) {
                    float offX = 70.0f * ms;
                    float offY = 80.0f * ms;
                    ImVec2 p0((float)monsterPos.X, (float)monsterPos.Y);
                    ImVec2 p1(p0.x + offX, p0.y - offY - 30.0f * ms);

                    const char* mName = isMinion ? "Minion" : monster.getMonsterName();
                    bool hasN = showN && mName && mName[0];
                    char hpBuf[32];
                    snprintf(hpBuf, sizeof(hpBuf), "%d", monster.m_Hp());
                    ImVec2 nSize = hasN ? ImGui::CalcTextSize(mName) : ImVec2(0, 0);
                    ImVec2 hSize = showH ? ImGui::CalcTextSize(hpBuf) : ImVec2(0, 0);
                    float pad = 10.0f * ms;
                    float totalW = nSize.x + hSize.x + pad * ((hasN && showH) ? 2.0f : 1.0f);
                    ImVec2 p2(p1.x + totalW, p1.y);

                    drawlist->AddLine(p0, p1, IM_COL32(115, 178, 255, 180), 1.2f);
                    drawlist->AddLine(p1, p2, IM_COL32(115, 178, 255, 180), 1.2f);
                    drawlist->AddCircleFilled(p0, 3.0f * ms, IM_COL32(115, 178, 255, 255), 10);

                    float curX = p1.x;
                    if (hasN) {
                        ImVec2 nt(ImVec2(curX, p1.y - nSize.y - 2.0f));
                        ImU32 nEdge = IM_COL32(0, 0, 0, 230);
                        drawlist->AddText(ImVec2(nt.x + 1, nt.y), nEdge, mName);
                        drawlist->AddText(ImVec2(nt.x - 1, nt.y), nEdge, mName);
                        drawlist->AddText(nt, IM_COL32(242, 245, 250, 255), mName);
                        curX += nSize.x + pad;
                    }
                    if (showH) {
                        ImVec2 ht(ImVec2(curX, p1.y - hSize.y - 2.0f));
                        ImU32 hEdge = IM_COL32(0, 0, 0, 230);
                        drawlist->AddText(ImVec2(ht.x + 1, ht.y), hEdge, hpBuf);
                        drawlist->AddText(ImVec2(ht.x - 1, ht.y), hEdge, hpBuf);
                        drawlist->AddText(ht, IM_COL32(52, 222, 115, 255), hpBuf);
                    }
                }

                if (!isMinion && Features::ESP::esp_creepHealth) {
                    Draw::HP2(drawlist, monsterPos, monster.m_Hp(), monster.m_HpMax());
                }

                if (Features::ESP::esp_creep_alert && monster.m_Hp() != monster.m_HpMax()) {
                    float yOff = (float)warnStack * 48.0f * ms * alertScale;
                    if (monster.isLord()) {
                        DrawMonsterWarning(drawlist, screen, "LORD",
                                           (float)monster.m_Hp(), (float)monster.m_HpMax(),
                                           IM_COL32(200, 110, 255, 255), yOff);
                        warnStack++;
                    } else if (monster.isTurtle() || monster.isHealingTurtle()) {
                        DrawMonsterWarning(drawlist, screen, "TURTLE",
                                           (float)monster.m_Hp(), (float)monster.m_HpMax(),
                                           IM_COL32(80, 220, 170, 255), yOff);
                        warnStack++;
                    }
                }
            }

            if (!Features::Skill::retri_near_enemy || enemyNear) {
                if (AuthSession::I().IsRetriAllowed() &&
                    ShouldTriggerRetriForMonster(monster, selfPlayer, monsterDistance, battleTime,
                                                 retriDamageVal, selfSpellCD == 0, retriBaseCdMs)) {
                    TriggerRetriTouch(screen, retriTriggered, selfSpellCD, battleTime);
                }
            }
        }

        // SV_READOUT: Self Visible Check readout. After the monster loop so the
        // viewer count covers heroes + minions + towers. Tracking marks
        // (m_skillEyeList) reveal even in bush / out of EyeRange, shown as
        // VISIBLE (MARK). Hold 1.5s so edge-of-range vision does not flicker.
        if (Features::ESP::esp_self_visible && drawlist) {
            static double svHoldUntil = 0.0;
            static bool svHoldMark = false;
            double nowS = ImGui::GetTime();
            if (svViewerCount > 0 || svMarked) { svHoldUntil = nowS + 1.5; svHoldMark = svMarked; }
            bool svShow = (svViewerCount > 0) || svMarked || (nowS < svHoldUntil);
            bool showMark = svMarked || (svHoldMark && nowS < svHoldUntil && svViewerCount == 0);
            ImFont* font = ImGui::GetFont();
            float fs = ImGui::GetFontSize() * 1.15f;
            if (svShow) {
                char buf[32];
                if (showMark) snprintf(buf, sizeof(buf), "VISIBLE (MARK)");
                else snprintf(buf, sizeof(buf), "VISIBLE x%d", svViewerCount > 0 ? svViewerCount : 1);
                float cx = screen.X * 0.5f;
                float cy = screen.Y * 0.10f;
                ImVec2 tsz = font->CalcTextSizeA(fs, FLT_MAX, 0.0f, buf);
                float pulse = 0.65f + 0.35f * sinf((float)nowS * 6.0f);
                ImU32 col = IM_COL32(255, (int)(60 + 40 * pulse), 60, 255);
                ImU32 edge = IM_COL32(0, 0, 0, 230);
                ImVec2 tp(cx - tsz.x * 0.5f, cy);
                drawlist->AddText(font, fs, ImVec2(tp.x + 1, tp.y), edge, buf);
                drawlist->AddText(font, fs, ImVec2(tp.x - 1, tp.y), edge, buf);
                drawlist->AddText(font, fs, tp, col, buf);
            } else {
                const char* buf = "HIDDEN";
                float cx = screen.X * 0.5f;
                float cy = screen.Y * 0.10f;
                ImVec2 tsz = font->CalcTextSizeA(fs, FLT_MAX, 0.0f, buf);
                ImVec2 tp(cx - tsz.x * 0.5f, cy);
                ImU32 edge = IM_COL32(0, 0, 0, 230);
                drawlist->AddText(font, fs, ImVec2(tp.x + 1, tp.y), edge, buf);
                drawlist->AddText(font, fs, ImVec2(tp.x - 1, tp.y), edge, buf);
                drawlist->AddText(font, fs, tp, IM_COL32(110, 230, 130, 255), buf);
            }
        }

        // Selena Abyssal Trap markers (Skill 1): world pos is the source of
        // truth — re-projected every frame via the existing transforms, so
        // camera / minimap / scale changes stay attached. Expiry 3s without
        // a sighting removes the diamond. No trap radius (not in game data).
        if (selActive && drawlist) {
            double nowTrap = ImGui::GetTime();
            float s = g_NazgGUI.getScale();
            if (s <= 0.0f) s = 1.0f;
            float pulse = 0.5f + 0.5f * sinf((float)nowTrap * 5.0f);
            // Abyssal purple palette: readable over any terrain, distinct from
            // the green/blue/red already used by ESP/minimap.
            ImU32 trapFill = IM_COL32(170, 60, 255, 115);
            ImU32 trapOutl = IM_COL32(210, 140, 255, (int)(170 + 85 * pulse));
            ImU32 trapMiniFill = IM_COL32(170, 60, 255, 240);
            ImU32 trapMiniOutl = IM_COL32(240, 210, 255, 255);
            ImU32 trapCenter = IM_COL32(255, 255, 255, 255);
            ImU32 trapEdge = IM_COL32(0, 0, 0, 235);
            ImFont* tfont = ImGui::GetFont();
            int mmSize = Features::Minimap::size;
            int mmX = EffMinimapX(), mmY = EffMinimapY();
            for (int ti = 0; ti < 16; ti++) {
                SelenaTrap& t = g_selenaTraps[ti];
                if (t.guid == 0) continue;
                if (nowTrap - t.lastSeen > 3.0) {
                    t = SelenaTrap{};
                    continue;
                }
                if (t.held) continue; // picked up — trap is in the hero
                // Marker only while the trap is in m_ShowMonsters — the same
                // list the minimap debug id uses. Pickup removes it there
                // instantly, so the diamond hides with it (0.2s grace for
                // one-frame gaps; ~12 frames @60fps — anti-flicker, snappy).
                if (nowTrap - t.worldSeen > 0.2f) continue;
                // Main map: filled diamond + pulse ring + white center + label.
                if (Features::ESP::selena_trap_map) {
                    Vector2 sp;
                    if (WorldToScreen(p_Matrix, screen, t.world, sp) &&
                        sp.X > 0 && sp.Y > 0 && sp.X < screen.X && sp.Y < screen.Y) {
                        float r = 11.0f * s;
                        float ring = r * (1.5f + 0.18f * sinf((float)nowTrap * 5.0f));
                        drawlist->AddCircle(ImVec2(sp.X, sp.Y), ring,
                                            IM_COL32(170, 60, 255, 60), 0, 1.5f * s);
                        DrawDiamondMarker(drawlist, sp.X, sp.Y, r, trapOutl,
                                          2.5f * s, trapFill, trapCenter);
                        float fs = 11.0f * s;
                        ImVec2 sz = tfont->CalcTextSizeA(fs, FLT_MAX, 0.0f, "TRAP");
                        ImVec2 tp(sp.X - sz.x * 0.5f, sp.Y + r + 3.0f * s);
                        drawlist->AddText(tfont, fs, ImVec2(tp.x + 1, tp.y), trapEdge, "TRAP");
                        drawlist->AddText(tfont, fs, ImVec2(tp.x - 1, tp.y), trapEdge, "TRAP");
                        drawlist->AddText(tfont, fs, ImVec2(tp.x, tp.y + 1), trapEdge, "TRAP");
                        drawlist->AddText(tfont, fs, tp, IM_COL32(245, 235, 255, 255), "TRAP");
                    }
                }
                // Minimap: filled diamond over a dark under-stroke (contrast),
                // clamped inside the minimap square.
                if (Features::ESP::selena_trap_minimap && mmSize > 0) {
                    Vector2 mm = Draw::Utils::WorldToMinimap(mapCamp, t.world, mmSize, mmX, mmY);
                    float rr = 6.0f * s + 2.0f;
                    float m = rr + 2.0f;
                    if (mm.X < (float)mmX + m) mm.X = (float)mmX + m;
                    if (mm.Y < (float)mmY + m) mm.Y = (float)mmY + m;
                    if (mm.X > (float)(mmX + mmSize) - m) mm.X = (float)(mmX + mmSize) - m;
                    if (mm.Y > (float)(mmY + mmSize) - m) mm.Y = (float)(mmY + mmSize) - m;
                    DrawDiamondMarker(drawlist, mm.X, mm.Y, rr, trapEdge, 3.5f);
                    DrawDiamondMarker(drawlist, mm.X, mm.Y, rr, trapMiniOutl,
                                      1.5f, trapMiniFill, trapCenter);
                }
            }
            // Abyssal Arrow: diamond marker + skillshot "danger lane"
            // (translucent band + bright core + animated dashes + range-end
            // tick). Turns red + faster pulse when the trajectory passes
            // within 1.4u (XZ) of you — the actual dodge cue. World-list
            // gate = shown only after release.
            if (Features::ESP::selena_arrow_map || Features::ESP::selena_arrow_minimap) {
                float apulse = 0.5f + 0.5f * sinf((float)nowTrap * 7.0f);
                ImU32 arrOutlBase = IM_COL32(255, (int)(150 + 70 * apulse), 60, 255);
                ImU32 arrFill = IM_COL32(255, 110, 30, 145);
                const float kArrowRange = 45.0f; // remaining flight reach shown
                for (int ai = 0; ai < 4; ai++) {
                    SelenaArrow& a = g_selenaArrows[ai];
                    if (a.guid == 0) continue;
                    if (nowTrap - a.lastSeen > 3.0) {
                        a = SelenaArrow{};
                        continue;
                    }
                    if (nowTrap - a.worldSeen > 0.2f) continue; // not released
                    bool hasDir = a.dir.X != 0.0f || a.dir.Y != 0.0f || a.dir.Z != 0.0f;
                    // Aimed-at-you (XZ): distance from self to the trajectory
                    // ray < 1.4u within range -> corridor goes red.
                    bool aimed = false;
                    Vector3 tipW = a.world;
                    if (hasDir) {
                        tipW.X = a.world.X + a.dir.X * kArrowRange;
                        tipW.Y = a.world.Y + a.dir.Y * kArrowRange;
                        tipW.Z = a.world.Z + a.dir.Z * kArrowRange;
                        float dx = a.dir.X, dz = a.dir.Z;
                        float dl = sqrtf(dx * dx + dz * dz);
                        if (dl > 0.05f) {
                            dx /= dl; dz /= dl;
                            Vector3 self = selfPlayer.m_vCachePosition();
                            float px = self.X - a.world.X, pz = self.Z - a.world.Z;
                            float tp = px * dx + pz * dz;
                            if (tp > 0.0f && tp < kArrowRange) {
                                float ex = self.X - (a.world.X + dx * tp);
                                float ez = self.Z - (a.world.Z + dz * tp);
                                if (sqrtf(ex * ex + ez * ez) < 1.4f) aimed = true;
                            }
                        }
                    }
                    float fastPulse = aimed
                        ? (0.5f + 0.5f * sinf((float)nowTrap * 14.0f))
                        : apulse;
                    ImU32 arrOutl = aimed
                        ? IM_COL32(255, (int)(70 + 70 * fastPulse), 55, 255)
                        : arrOutlBase;
                    ImU32 laneCol = aimed ? IM_COL32(255, 45, 35, 95) : IM_COL32(255, 140, 40, 55);
                    ImU32 coreCol = aimed ? IM_COL32(255, 80, 60, 245) : IM_COL32(255, 195, 75, 240);
                    ImU32 dashCol = aimed ? IM_COL32(255, 190, 170, 255) : IM_COL32(255, 235, 160, 255);
                    // Main map: marker + lane + core + flowing dashes + end tick.
                    if (Features::ESP::selena_arrow_map) {
                        Vector2 sp;
                        if (WorldToScreen(p_Matrix, screen, a.world, sp) &&
                            sp.X > 0 && sp.Y > 0 && sp.X < screen.X && sp.Y < screen.Y) {
                            float r = 8.0f * s;
                            DrawDiamondMarker(drawlist, sp.X, sp.Y, r, arrOutl,
                                              2.2f * s, arrFill, trapCenter);
                            Vector2 tipS;
                            if (hasDir && WorldToScreen(p_Matrix, screen, tipW, tipS)) {
                                ImVec2 A(sp.X, sp.Y), B(tipS.X, tipS.Y);
                                float sx = B.x - A.x, sy = B.y - A.y;
                                float segLen = sqrtf(sx * sx + sy * sy);
                                if (segLen > 4.0f) {
                                    float nx = -sy / segLen, ny = sx / segLen;
                                    float hw = 7.0f * s * 0.5f;
                                    ImVec2 A1(A.x + nx * hw, A.y + ny * hw);
                                    ImVec2 A2(A.x - nx * hw, A.y - ny * hw);
                                    ImVec2 B1(B.x + nx * hw, B.y + ny * hw);
                                    ImVec2 B2(B.x - nx * hw, B.y - ny * hw);
                                    // Lane band (two triangles).
                                    drawlist->AddTriangleFilled(A1, B1, B2, laneCol);
                                    drawlist->AddTriangleFilled(A1, B2, A2, laneCol);
                                    // Bright core.
                                    drawlist->AddLine(A, B, coreCol, 2.0f * s);
                                    // Animated dashes flowing toward the tip.
                                    const float kPeriod = 0.10f, kDash = 0.045f;
                                    float phase = fmodf((float)nowTrap * 1.6f, kPeriod);
                                    for (float u = phase; u + kDash < 1.0f; u += kPeriod) {
                                        ImVec2 p0(A.x + sx * u, A.y + sy * u);
                                        ImVec2 p1(A.x + sx * (u + kDash), A.y + sy * (u + kDash));
                                        drawlist->AddLine(p0, p1, dashCol, 3.5f * s);
                                    }
                                    // Range-end tick (perpendicular cap).
                                    drawlist->AddLine(
                                        ImVec2(B.x - nx * 6.0f * s, B.y - ny * 6.0f * s),
                                        ImVec2(B.x + nx * 6.0f * s, B.y + ny * 6.0f * s),
                                        coreCol, 2.5f * s);
                                }
                            }
                        }
                    }
                    // Minimap: small marker + lane/core clipped to the square.
                    if (Features::ESP::selena_arrow_minimap && mmSize > 0) {
                        Vector2 mm = Draw::Utils::WorldToMinimap(mapCamp, a.world, mmSize, mmX, mmY);
                        float rr = 5.0f * s + 2.0f;
                        float m = rr + 2.0f;
                        if (mm.X < (float)mmX + m) mm.X = (float)mmX + m;
                        if (mm.Y < (float)mmY + m) mm.Y = (float)mmY + m;
                        if (mm.X > (float)(mmX + mmSize) - m) mm.X = (float)(mmX + mmSize) - m;
                        if (mm.Y > (float)(mmY + mmSize) - m) mm.Y = (float)(mmY + mmSize) - m;
                        DrawDiamondMarker(drawlist, mm.X, mm.Y, rr, trapEdge, 3.5f);
                        DrawDiamondMarker(drawlist, mm.X, mm.Y, rr,
                                          aimed ? IM_COL32(255, 160, 140, 255)
                                                : IM_COL32(255, 210, 150, 255),
                                          1.5f, aimed ? IM_COL32(255, 70, 50, 245)
                                                      : IM_COL32(255, 110, 30, 245),
                                          trapCenter);
                        if (hasDir) {
                            Vector2 tipM = Draw::Utils::WorldToMinimap(mapCamp, tipW, mmSize, mmX, mmY);
                            drawlist->PushClipRect(ImVec2((float)mmX, (float)mmY),
                                                   ImVec2((float)(mmX + mmSize),
                                                          (float)(mmY + mmSize)), true);
                            ImVec2 A(mm.X, mm.Y), B(tipM.X, tipM.Y);
                            float sx = B.x - A.x, sy = B.y - A.y;
                            float segLen = sqrtf(sx * sx + sy * sy);
                            if (segLen > 3.0f) {
                                float nx = -sy / segLen, ny = sx / segLen;
                                float hw = 1.6f;
                                ImVec2 A1(A.x + nx * hw, A.y + ny * hw);
                                ImVec2 A2(A.x - nx * hw, A.y - ny * hw);
                                ImVec2 B1(B.x + nx * hw, B.y + ny * hw);
                                ImVec2 B2(B.x - nx * hw, B.y - ny * hw);
                                drawlist->AddTriangleFilled(A1, B1, B2, laneCol);
                                drawlist->AddTriangleFilled(A1, B2, A2, laneCol);
                                drawlist->AddLine(A, B,
                                                  aimed ? IM_COL32(255, 90, 70, 250)
                                                        : IM_COL32(255, 190, 100, 250),
                                                  1.8f);
                            }
                            drawlist->PopClipRect();
                        }
                    }
                }
            }
        }

        // Linear projectile overlays shared by Moskov's map-wide ultimate and
        // Novaria's outgoing Skill 2 sphere.
        if ((moskovActive || novariaActive) && drawlist) {
            auto drawLineProjectiles = [&](LineProjectile* tracks, int count, float range,
                                           bool showMap, bool showMinimap, const char* label,
                                           ImU32 markerFill, ImU32 markerOutl, ImU32 laneBase) {
                double now = ImGui::GetTime();
                float s = g_NazgGUI.getScale();
                if (s <= 0.0f) s = 1.0f;
                ImFont* font = ImGui::GetFont();
                int mmSize = Features::Minimap::size;
                int mmX = EffMinimapX(), mmY = EffMinimapY();
                for (int i = 0; i < count; i++) {
                    LineProjectile& p = tracks[i];
                    if (p.guid == 0) continue;
                    if (now - p.lastSeen > 3.0) { p = LineProjectile{}; continue; }
                    if (!p.released || now - p.worldSeen > 0.2) continue;
                    float dx = p.dir.X, dz = p.dir.Z;
                    float dl = sqrtf(dx * dx + dz * dz);
                    if (dl <= 0.05f) continue;
                    dx /= dl; dz /= dl;
                    Vector3 tip = p.world;
                    tip.X += dx * range;
                    tip.Z += dz * range;
                    Vector3 self = selfPlayer.m_vCachePosition();
                    float px = self.X - p.world.X, pz = self.Z - p.world.Z;
                    float along = px * dx + pz * dz;
                    float ex = self.X - (p.world.X + dx * along);
                    float ez = self.Z - (p.world.Z + dz * along);
                    bool aimed = along > 0.0f && along < range && sqrtf(ex * ex + ez * ez) < 1.4f;
                    ImU32 lane = aimed ? IM_COL32(255, 65, 55, 245) : laneBase;
                    ImU32 marker = aimed ? IM_COL32(255, 90, 70, 255) : markerOutl;

                    if (showMap) {
                        Vector2 sp, tipS;
                        if (WorldToScreen(p_Matrix, screen, p.world, sp) &&
                            sp.X > 0 && sp.Y > 0 && sp.X < screen.X && sp.Y < screen.Y) {
                            float r = 8.0f * s;
                            DrawDiamondMarker(drawlist, sp.X, sp.Y, r, marker, 2.2f * s,
                                              markerFill, IM_COL32(255, 255, 255, 255));
                            if (WorldToScreen(p_Matrix, screen, tip, tipS))
                                drawlist->AddLine(ImVec2(sp.X, sp.Y), ImVec2(tipS.X, tipS.Y), lane, 2.0f * s);
                            float fs = 10.0f * s;
                            ImVec2 sz = font->CalcTextSizeA(fs, FLT_MAX, 0.0f, label);
                            ImVec2 text(sp.X - sz.x * 0.5f, sp.Y + r + 3.0f * s);
                            drawlist->AddText(font, fs, ImVec2(text.x + 1, text.y), IM_COL32(0, 0, 0, 230), label);
                            drawlist->AddText(font, fs, text, IM_COL32(245, 245, 250, 255), label);
                        }
                    }
                    if (showMinimap && mmSize > 0) {
                        Vector2 mm = Draw::Utils::WorldToMinimap(mapCamp, p.world, mmSize, mmX, mmY);
                        Vector2 tipM = Draw::Utils::WorldToMinimap(mapCamp, tip, mmSize, mmX, mmY);
                        float rr = 5.0f * s + 2.0f;
                        float m = rr + 2.0f;
                        mm.X = std::clamp(mm.X, (float)mmX + m, (float)(mmX + mmSize) - m);
                        mm.Y = std::clamp(mm.Y, (float)mmY + m, (float)(mmY + mmSize) - m);
                        drawlist->PushClipRect(ImVec2((float)mmX, (float)mmY),
                                               ImVec2((float)(mmX + mmSize), (float)(mmY + mmSize)), true);
                        drawlist->AddLine(ImVec2(mm.X, mm.Y), ImVec2(tipM.X, tipM.Y), lane, 1.8f);
                        drawlist->PopClipRect();
                        DrawDiamondMarker(drawlist, mm.X, mm.Y, rr, IM_COL32(0, 0, 0, 235), 3.5f);
                        DrawDiamondMarker(drawlist, mm.X, mm.Y, rr, marker, 1.5f,
                                          markerFill, IM_COL32(255, 255, 255, 255));
                    }
                }
            };
            if (moskovActive) {
                // 200u deliberately extends beyond the 74.11u minimap half-span;
                // clipping makes the lane end at the map boundary.
                drawLineProjectiles(g_moskovSpears, 4, 200.0f,
                                    Features::ESP::moskov_ultimate_map,
                                    Features::ESP::moskov_ultimate_minimap,
                                    "SPEAR", IM_COL32(170, 55, 85, 145),
                                    IM_COL32(255, 130, 160, 255), IM_COL32(240, 80, 115, 240));
            }
            if (novariaActive) {
                drawLineProjectiles(g_novariaShots, 4, 60.0f,
                                    Features::ESP::novaria_skill2_map,
                                    Features::ESP::novaria_skill2_minimap,
                                    "ASTRAL", IM_COL32(55, 165, 235, 145),
                                    IM_COL32(120, 220, 255, 255), IM_COL32(65, 190, 255, 240));
            }
        }

        // Diggie Auto Alarm Bomb: one menu toggle intentionally drives both
        // map surfaces. The world-list freshness gate prevents stale markers
        // when a bomb despawns between scans.
        if (diggieBombActive && drawlist) {
            double nowBomb = ImGui::GetTime();
            float s = g_NazgGUI.getScale();
            if (s <= 0.0f) s = 1.0f;
            float pulse = 0.5f + 0.5f * sinf((float)nowBomb * 6.0f);
            ImU32 bombFill = IM_COL32(255, 95, 40, 125);
            ImU32 bombOutl = IM_COL32(255, (int)(180 + 60 * pulse), 75, 255);
            ImU32 bombMiniFill = IM_COL32(255, 100, 45, 245);
            ImU32 bombMiniOutl = IM_COL32(255, 235, 180, 255);
            ImU32 bombCenter = IM_COL32(255, 255, 255, 255);
            ImU32 bombEdge = IM_COL32(0, 0, 0, 235);
            ImFont* font = ImGui::GetFont();
            int mmSize = Features::Minimap::size;
            int mmX = EffMinimapX(), mmY = EffMinimapY();
            for (int i = 0; i < 16; i++) {
                DiggieAlarmBomb& bomb = g_diggieAlarmBombs[i];
                if (bomb.guid == 0) continue;
                if (nowBomb - bomb.lastSeen > 3.0) {
                    bomb = DiggieAlarmBomb{};
                    continue;
                }
                if (nowBomb - bomb.worldSeen > 0.2) continue;

                Vector2 sp;
                if (WorldToScreen(p_Matrix, screen, bomb.world, sp) &&
                    sp.X > 0 && sp.Y > 0 && sp.X < screen.X && sp.Y < screen.Y) {
                    float r = 11.0f * s;
                    drawlist->AddCircle(ImVec2(sp.X, sp.Y), r * (1.5f + 0.18f * pulse),
                                        IM_COL32(255, 95, 40, 65), 0, 1.5f * s);
                    DrawDiamondMarker(drawlist, sp.X, sp.Y, r, bombOutl,
                                      2.5f * s, bombFill, bombCenter);
                    float fs = 11.0f * s;
                    ImVec2 sz = font->CalcTextSizeA(fs, FLT_MAX, 0.0f, "BOMB");
                    ImVec2 tp(sp.X - sz.x * 0.5f, sp.Y + r + 3.0f * s);
                    drawlist->AddText(font, fs, ImVec2(tp.x + 1, tp.y), bombEdge, "BOMB");
                    drawlist->AddText(font, fs, ImVec2(tp.x - 1, tp.y), bombEdge, "BOMB");
                    drawlist->AddText(font, fs, tp, IM_COL32(255, 245, 220, 255), "BOMB");
                }

                if (mmSize > 0) {
                    Vector2 mm = Draw::Utils::WorldToMinimap(mapCamp, bomb.world, mmSize, mmX, mmY);
                    float rr = 6.0f * s + 2.0f;
                    float m = rr + 2.0f;
                    if (mm.X < (float)mmX + m) mm.X = (float)mmX + m;
                    if (mm.Y < (float)mmY + m) mm.Y = (float)mmY + m;
                    if (mm.X > (float)(mmX + mmSize) - m) mm.X = (float)(mmX + mmSize) - m;
                    if (mm.Y > (float)(mmY + mmSize) - m) mm.Y = (float)(mmY + mmSize) - m;
                    DrawDiamondMarker(drawlist, mm.X, mm.Y, rr, bombEdge, 3.5f);
                    DrawDiamondMarker(drawlist, mm.X, mm.Y, rr, bombMiniOutl,
                                      1.5f, bombMiniFill, bombCenter);
                }
            }
        }

        // Minimap countdown digits for waiting (dead) camps: digits only, no dot.
        if (Features::Minimap::enable && Features::Minimap::monsters) {
            // Logic-list digits: single source, all camps.
            for (int k = 0; k < LogicFactCount; k++) {
                if (!LogicFacts[k].valid || LogicFacts[k].remaining <= 0) continue;
                if (LogicFacts[k].remaining <= 15 && IsMajorCamp(LogicFacts[k].templateId)) continue;
                if (IsPropType(ShowTypeOf(LogicFacts[k].monsterId))) continue;
                if (!RespawnShown(LogicFacts[k].templateId)) continue;
                Vector2 mm = Draw::Utils::WorldToMinimap(mapCamp, LogicFacts[k].pos, Features::Minimap::size, EffMinimapX(), EffMinimapY());
                ApplyMonsterOffsets(LogicFacts[k].templateId, mm, true, baseMm, mapCenter);
                DrawStrokeDigit(drawlist, mm, LogicFacts[k].remaining);
            }
        }

        if(retriTriggered && selfSpellCD != 0) {
            retriTriggered = false;
        }

        // Esp Panel: scan/draw ultimate + battle-spell; recall FSM lives in ItemScan.
        ItemScan(playerCount, battleTime);
        ItemDraw(drawlist, screen, battleTime);
        DrawRecallAlerts(drawlist, screen, battleTime);

    }

}

#endif // NAZG_HACK_H
