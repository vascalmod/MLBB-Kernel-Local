//
// Created by Carl Fritz Sudila on 5/13/25.
//

#ifndef NAZG_ROOMINFO_H
#define NAZG_ROOMINFO_H

#include <string>

inline int32_t myCamp = -1;
inline bool g_showPlayerDetails = false;
inline bool g_showPlayerDetailInRoom = false;
inline RoomData_t g_selectedPlayer = {};
inline int g_selectedPlayerIndex = -1;
inline int g_roomPlayerCount = 0;

static const char* GetRoleName(uint32_t road) {
    switch (road) {
        case 1: return "EXP";
        case 2: return "Mid";
        case 3: return "Roam";
        case 4: return "Jungle";
        case 5: return "Gold";
        default: return "-";
    }
}

static const char* GetHeroNameById(int id) {
    static const char *strHero[] = {
        "-", "Miya", "Balmond", "Saber", "Alice",
        "Nana", "Tigreal", "Alucard", "Karina", "Akai",
        "Franco", "Bane", "Bruno", "Clint", "Rafaela",
        "Eudora", "Zilong", "Fanny", "Layla", "Minotaur",
        "Lolita", "Hayabusa", "Freya", "Gord", "Natalia",
        "Kagura", "Chou", "Sun", "Alpha", "Ruby",
        "Yi Sun-shin", "Moskov", "Johnson", "Cyclops", "Estes",
        "Hilda", "Aurora", "Lapu-Lapu", "Vexana", "Roger",
        "Karrie", "Gatotkaca", "Harley", "Irithel", "Grock",
        "Argus", "Odette", "Lancelot", "Diggie", "Hylos",
        "Zhask", "Helcurt", "Pharsa", "Lesley", "Jawhead",
        "Angela", "Gusion", "Valir", "Martis", "Uranus",
        "Hanabi", "Chang'e", "Kaja", "Selena", "Aldous",
        "Claude", "Vale", "Leomord", "Lunox", "Hanzo",
        "Belerick", "Kimmy", "Thamuz", "Harith", "Minsitthar",
        "Kadita", "Faramis", "Badang", "Khufra", "Granger",
        "Guinevere", "Esmeralda", "Terizla", "X.Borg", "Ling",
        "Dyrroth", "Lylia", "Baxia", "Masha", "Wanwan",
        "Silvanna", "Cecilion", "Carmilla", "Atlas", "Popol & Kupa",
        "Yu Zhong", "Luo Yi", "Benedetta", "Khaleed", "Barats",
        "Brody", "Yve", "Mathilda", "Paquito", "Gloo",
        "Beatrix", "Phoveus", "Natan", "Aulus", "Aamon",
        "Valentina", "Edith", "Floryn", "Yin", "Melissa",
        "Xavier", "Julian", "Fredrinn", "Joy", "Novaria",
        "Arlott", "Ixia", "Nolan", "Cici", "Chip",
        "Zhuxin", "Suyou", "Lukas", "Kalea", "Zetian", "Obsidia", "Sora", "Marcel", "Hirara", "Dori"
    };
    if (id < 0 || id >= (int)(sizeof(strHero) / sizeof(strHero[0])))
        return "-";
    return strHero[id];
}

struct HeroCountPair {
    int heroId;
    uint32_t count;
};

static int GetTopHeroes(uintptr_t dictPtr, HeroCountPair* outTop, int maxCount) {
    if (!dictPtr) return 0;
    auto dict = activeBackend().read<Dictionary<uint32_t, uint32_t>>(dictPtr);
    if (!dict.isValid() || dict.getCount() <= 0) return 0;
    int filled = 0;
    for (int i = 0; i < dict.getCount(); i++) {
        struct __attribute__((packed)) DictEntry {
            int hashCode;
            int next;
            uint32_t key;
            uint32_t value;
        };
        DictEntry entry = activeBackend().read<DictEntry>(dict.entries + 0x20 + sizeof(DictEntry) * i);
        if (entry.hashCode > 0 && entry.value > 0) {
            if (filled < maxCount) {
                outTop[filled++] = { (int)entry.key, entry.value };
            } else {
                int minIdx = 0;
                for (int j = 1; j < maxCount; j++)
                    if (outTop[j].count < outTop[minIdx].count) minIdx = j;
                if (entry.value > outTop[minIdx].count)
                    outTop[minIdx] = { (int)entry.key, entry.value };
            }
        }
    }
    for (int i = 0; i < filled - 1; i++) {
        for (int j = i + 1; j < filled; j++) {
            if (outTop[j].count > outTop[i].count) {
                HeroCountPair tmp = outTop[i];
                outTop[i] = outTop[j];
                outTop[j] = tmp;
            }
        }
    }
    return filled;
}

static const char* GetAchievementTitle(uint32_t road) {
    switch (road) {
        case 1: return "Titan";
        case 2: return "Archmage";
        case 3: return "Guardian";
        case 4: return "Slayer";
        case 5: return "Deadeye";
        default: return "-";
    }
}

static bool CanHeroPlayRole(uint32_t id, uint32_t role) {
    switch (role) {
        case 1: // EXP — exp_lane.heroes from hero.json
            switch (id) {
                case 2: case 7: case 11: case 16: case 22: case 26: case 27: case 28: case 29: case 35:
                case 37: case 41: case 45: case 54: case 59: case 64: case 72: case 74: case 80: case 82:
                case 83: case 85: case 88: case 95: case 97: case 98: case 103: case 104: case 106: case 111:
                case 113: case 120: case 123: case 126: case 127: case 128: case 131:
                    return true;
                default: return false;
            }
        case 2: // Mid — mid_lane.heroes from hero.json
            switch (id) {
                case 4: case 5: case 15: case 23: case 25: case 33: case 36: case 38: case 42: case 46:
                case 50: case 52: case 57: case 61: case 63: case 66: case 68: case 73: case 75: case 86:
                case 91: case 96: case 101: case 110: case 115: case 119: case 125: case 129: case 134:
                    return true;
                default: return false;
            }
        case 3: // Roam — roam.heroes from hero.json
            switch (id) {
                case 3: case 6: case 10: case 14: case 19: case 20: case 24: case 27: case 32: case 34:
                case 35: case 41: case 44: case 48: case 49: case 54: case 55: case 59: case 62: case 70:
                case 75: case 78: case 88: case 92: case 93: case 102: case 104: case 112: case 120: case 124:
                case 128: case 132:
                    return true;
                default: return false;
            }
        case 4: // Jungle — jungle.heroes + all can_junle from hero.json
            switch (id) {
                case 2: case 3: case 4: case 7: case 8: case 9: case 11: case 16: case 17: case 21:
                case 22: case 27: case 28: case 30: case 33: case 39: case 42: case 47: case 51: case 54:
                case 56: case 58: case 59: case 63: case 64: case 67: case 69: case 72: case 73: case 79:
                case 80: case 83: case 84: case 85: case 87: case 88: case 94: case 97: case 99: case 103:
                case 108: case 109: case 113: case 116: case 117: case 118: case 122: case 126: case 127: case 133:
                    return true;
                default: return false;
            }
        case 5: // Gold — gold_lane.heroes from hero.json
            switch (id) {
                case 1: case 12: case 13: case 18: case 22: case 30: case 31: case 39: case 40: case 43:
                case 53: case 60: case 65: case 71: case 79: case 89: case 94: case 100: case 105: case 107:
                case 121: case 130:
                    return true;
                default: return false;
            }
        default: return false;
    }
}

inline int selectedTopHeroCount = 0;
inline HeroCountPair selectedTopHeroes[10] = {};

static constexpr const char* tier[] {
    "I", "II", "III", "IV", "V", "Mythic", "Honor", "Immortal", "Glory"
};

static const char *strRank[] = {
    // Warrior: indices 0-10
    "Warrior III ★ 1",  // 0
    "Warrior III ★ 2",  // 1
    "Warrior III ★ 3",  // 2
    "Warrior II ★ 0",   // 3
    "Warrior II ★ 1",   // 4
    "Warrior II ★ 2",   // 5
    "Warrior II ★ 3",   // 6
    "Warrior I ★ 0",    // 7
    "Warrior I ★ 1",    // 8
    "Warrior I ★ 2",    // 9
    "Warrior I ★ 3",    // 10
    
    // Elite: indices 11-25
    "Elite III ★ 0",    // 11
    "Elite III ★ 1",    // 12
    "Elite III ★ 2",    // 13
    "Elite III ★ 3",    // 14
    "Elite III ★ 4",    // 15
    "Elite II ★ 0",     // 16
    "Elite II ★ 1",     // 17
    "Elite II ★ 2",     // 18
    "Elite II ★ 3",     // 19
    "Elite II ★ 4",     // 20
    "Elite I ★ 0",      // 21
    "Elite I ★ 1",      // 22
    "Elite I ★ 2",      // 23
    "Elite I ★ 3",      // 24
    "Elite I ★ 4",      // 25
    
    // Master: indices 26-45
    "Master IV ★ 0",    // 26
    "Master IV ★ 1",    // 27
    "Master IV ★ 2",    // 28
    "Master IV ★ 3",    // 29
    "Master IV ★ 4",    // 30
    "Master III ★ 0",   // 31
    "Master III ★ 1",   // 32
    "Master III ★ 2",   // 33
    "Master III ★ 3",   // 34
    "Master III ★ 4",   // 35
    "Master II ★ 0",    // 36
    "Master II ★ 1",    // 37
    "Master II ★ 2",    // 38
    "Master II ★ 3",    // 39
    "Master II ★ 4",    // 40
    "Master I ★ 0",     // 41
    "Master I ★ 1",     // 42
    "Master I ★ 2",     // 43
    "Master I ★ 3",     // 44
    "Master I ★ 4",     // 45
    
    // Grandmaster: indices 46-75
    "Grandmaster V ★ 0",    // 46
    "Grandmaster V ★ 1",    // 47
    "Grandmaster V ★ 2",    // 48
    "Grandmaster V ★ 3",    // 49
    "Grandmaster V ★ 4",    // 50
    "Grandmaster V ★ 5",    // 51
    "Grandmaster IV ★ 0",   // 52
    "Grandmaster IV ★ 1",   // 53
    "Grandmaster IV ★ 2",   // 54
    "Grandmaster IV ★ 3",   // 55
    "Grandmaster IV ★ 4",   // 56
    "Grandmaster IV ★ 5",   // 57
    "Grandmaster III ★ 0",  // 58
    "Grandmaster III ★ 1",  // 59
    "Grandmaster III ★ 2",  // 60
    "Grandmaster III ★ 3",  // 61
    "Grandmaster III ★ 4",  // 62
    "Grandmaster III ★ 5",  // 63
    "Grandmaster II ★ 0",   // 64
    "Grandmaster II ★ 1",   // 65
    "Grandmaster II ★ 2",   // 66
    "Grandmaster II ★ 3",   // 67
    "Grandmaster II ★ 4",   // 68
    "Grandmaster II ★ 5",   // 69
    "Grandmaster I ★ 0",    // 70
    "Grandmaster I ★ 1",    // 71
    "Grandmaster I ★ 2",    // 72
    "Grandmaster I ★ 3",    // 73
    "Grandmaster I ★ 4",    // 74
    "Grandmaster I ★ 5",    // 75
    
    // Epic: indices 76-105
    "Epic V ★ 0",       // 76
    "Epic V ★ 1",       // 77
    "Epic V ★ 2",       // 78
    "Epic V ★ 3",       // 79
    "Epic V ★ 4",       // 80
    "Epic V ★ 5",       // 81
    "Epic IV ★ 0",      // 82
    "Epic IV ★ 1",      // 83
    "Epic IV ★ 2",      // 84
    "Epic IV ★ 3",      // 85
    "Epic IV ★ 4",      // 86
    "Epic IV ★ 5",      // 87
    "Epic III ★ 0",     // 88
    "Epic III ★ 1",     // 89
    "Epic III ★ 2",     // 90
    "Epic III ★ 3",     // 91
    "Epic III ★ 4",     // 92
    "Epic III ★ 5",     // 93
    "Epic II ★ 0",      // 94
    "Epic II ★ 1",      // 95
    "Epic II ★ 2",      // 96
    "Epic II ★ 3",      // 97
    "Epic II ★ 4",      // 98
    "Epic II ★ 5",      // 99
    "Epic I ★ 0",       // 100
    "Epic I ★ 1",       // 101
    "Epic I ★ 2",       // 102
    "Epic I ★ 3",       // 103
    "Epic I ★ 4",       // 104
    "Epic I ★ 5",       // 105
    
    // Legend: indices 106-135
    "Legend V ★ 0",     // 106
    "Legend V ★ 1",     // 107
    "Legend V ★ 2",     // 108
    "Legend V ★ 3",     // 109
    "Legend V ★ 4",     // 110
    "Legend V ★ 5",     // 111
    "Legend IV ★ 0",    // 112
    "Legend IV ★ 1",    // 113
    "Legend IV ★ 2",    // 114
    "Legend IV ★ 3",    // 115
    "Legend IV ★ 4",    // 116
    "Legend IV ★ 5",    // 117
    "Legend III ★ 0",   // 118
    "Legend III ★ 1",   // 119
    "Legend III ★ 2",   // 120
    "Legend III ★ 3",   // 121
    "Legend III ★ 4",   // 122
    "Legend III ★ 5",   // 123
    "Legend II ★ 0",    // 124
    "Legend II ★ 1",    // 125
    "Legend II ★ 2",    // 126
    "Legend II ★ 3",    // 127
    "Legend II ★ 4",    // 128
    "Legend II ★ 5",    // 129
    "Legend I ★ 0",     // 130
    "Legend I ★ 1",     // 131
    "Legend I ★ 2",     // 132
    "Legend I ★ 3",     // 133
    "Legend I ★ 4",     // 134
    "Legend I ★ 5"      // 135
};

const char *GetRankTier(int index);
int GetStarNumber(int index);

inline IconManager &IconManagerInst = IconManager::Get();
inline uintptr_t RoomBuffer[10];

struct Ptrs_t {
    uintptr_t SystemDataClass;
    uintptr_t SystemDataStaticFields;
    uintptr_t RoomPlayerInfoPtr;

    void ResetPtrs() {
        *this = {};
    }
};

    // Fresh-resolve every call: rooms replace the dict object, cached ptrs go stale.
    inline uintptr_t DbgRoomPtr = 0;
    inline int DbgRoomCount = -1;
    inline int DbgRoomListSize = -1;
    inline int DbgRoomFrame = 0;

    inline Dictionary<uint64_t, uintptr_t> RoomPlayerInfoList;
    inline uint64_t g_uiID = 0;

    // Last-good names keyed by uid: pick events rebuild row objects and the
    // name string swap tears our two-step read (struct, then string).
    struct NameCacheEntry { uint64_t l = 0; uint64_t b = 0; char name[64] = {}; bool valid = false; };
    inline NameCacheEntry NameCache[16] {};
    inline void StoreCachedName(uint64_t l, uint64_t b, const std::string& n) {
        if ((!l && !b) || n.empty()) return;
        int free = -1;
        for (int i = 0; i < 16; i++) {
            if (NameCache[i].valid && NameCache[i].l == l && NameCache[i].b == b) {
                snprintf(NameCache[i].name, sizeof(NameCache[i].name), "%s", n.c_str());
                return;
            }
            if (!NameCache[i].valid && free < 0) free = i;
        }
        if (free < 0) free = 0;
        NameCache[free].l = l; NameCache[free].b = b;
        snprintf(NameCache[free].name, sizeof(NameCache[free].name), "%s", n.c_str());
        NameCache[free].valid = true;
    }
    inline std::string LookupCachedName(uint64_t l, uint64_t b) {
        if (!l && !b) return {};
        for (int i = 0; i < 16; i++)
            if (NameCache[i].valid && NameCache[i].l == l && NameCache[i].b == b) return std::string(NameCache[i].name);
        return {};
    }
    inline Ptrs_t ptrs;

    // Re-resolve the selected player's row by uid: the click-time snapshot's
    // pointers dangle once the room updates, and tables don't run behind detail.
    inline bool RefreshSelectedPlayer() {
        if ((g_selectedPlayer.lUid() == 0 && g_selectedPlayer.bUid() == 0) || !ptrs.SystemDataStaticFields)
            return false;
        uintptr_t rp = activeBackend().read<uintptr_t>(ptrs.SystemDataStaticFields + SystemData_m_RoomPlayerInfo);
        if (!rp) return false;
        auto rl2 = activeBackend().read<Dictionary<uint64_t, uintptr_t>>(rp);
        if (!rl2.isValid() || rl2.getCount() <= 0) return false;
        List<uintptr_t> cur = activeBackend().read<List<uintptr_t>>(rl2.getValue(rl2.getCount() - 1));
        int n = cur.getSize();
        if (n <= 0 || n > 10) return false;
        if (!cur.ReadToBuffer(RoomBuffer, 10)) return false;
        for (int i = 0; i < n; i++) {
            if (!RoomBuffer[i]) continue;
            RoomData_t d = RoomData_t::Read(RoomBuffer[i]);
            if (d.lUid() == g_selectedPlayer.lUid() && d.bUid() == g_selectedPlayer.bUid()) {
                g_selectedPlayerIndex = i;
                g_selectedPlayer = d;
                return true;
            }
        }
        return false;
    }


void DraftPrediction() {
    if(!ptrs.SystemDataClass) {
        ptrs.SystemDataClass = activeBackend().read<uintptr_t>(g_Module + SystemData_Class);
        if(!ptrs.SystemDataClass){ ptrs.ResetPtrs(); return; }
    }
    if(!ptrs.SystemDataStaticFields) {
        ptrs.SystemDataStaticFields = activeBackend().read<uintptr_t>(ptrs.SystemDataClass + TypeInfo2StaticFields);
        if(!ptrs.SystemDataStaticFields) { ptrs.ResetPtrs(); return; }
    }
    if(ptrs.SystemDataStaticFields) {
        g_uiID = activeBackend().read<uint64_t>(ptrs.SystemDataStaticFields + SystemData_m_uiID);
    }
    // Fresh-resolve: rooms replace the dict object, cached ptrs go stale-but-readable.
    ptrs.RoomPlayerInfoPtr = activeBackend().read<uintptr_t>(ptrs.SystemDataStaticFields + SystemData_m_RoomPlayerInfo);
    if(!ptrs.RoomPlayerInfoPtr) { ptrs.ResetPtrs(); return; }
    RoomPlayerInfoList = activeBackend().read<Dictionary<uint64_t, uintptr_t>>(ptrs.RoomPlayerInfoPtr);
    if(!RoomPlayerInfoList.isValid()) { ptrs.ResetPtrs(); return; }

    List<uintptr_t> currentRoomData = activeBackend().read<List<uintptr_t>>(RoomPlayerInfoList.getValue(RoomPlayerInfoList.getCount() - 1));
    if(!currentRoomData.ReadToBuffer(RoomBuffer, 10)) return;

    int dataCount = currentRoomData.getSize();
    if (dataCount > 10) dataCount = 10;

    auto GetPredictedHero = [](uintptr_t dictPtr, uint32_t role) -> uint32_t {
        if (!dictPtr || role == 0) return 0;
        auto dict = activeBackend().read<Dictionary<uint32_t, uint32_t>>(dictPtr);
        if (!dict.isValid() || dict.getCount() <= 0) return 0;
        int readCount = dict.getCount() > 128 ? 128 : dict.getCount();
        Dictionary<uint32_t, uint32_t>::Entry entries[128];
        activeBackend().read(dict.entries + 0x20, entries, sizeof(Dictionary<uint32_t, uint32_t>::Entry) * readCount);
        uint32_t bestId = 0;
        uint64_t bestScore = 0;
        for (int i = 0; i < readCount; i++) {
            if (entries[i].hashCode > 0 && entries[i].value > 0 && CanHeroPlayRole(entries[i].key, role)) {
                uint64_t score = entries[i].value;
                if (score > bestScore) {
                    bestScore = score;
                    bestId = entries[i].key;
                }
            }
        }
        return bestId;
    };

    // First pass: detect local player's camp
    int32_t camp = -1;
    for(int i = 0; i < dataCount && camp == -1; i++) {
        uintptr_t ptr = RoomBuffer[i];
        if(!ptr) continue;
        RoomData_t data = RoomData_t::Read(ptr);
        if (g_uiID == data.lUid() || g_uiID == data.bUid())
            camp = data.iCamp();
    }

    if (camp == -1) return;

    // Second pass: collect predicted heroes by role index (1-5)
    uint32_t enemyHeroes[6] = {}, teamHeroes[6] = {};

    for(int i = 0; i < dataCount; i++) {
        uintptr_t ptr = RoomBuffer[i];
        if(!ptr) continue;
        RoomData_t data = RoomData_t::Read(ptr);
        uint32_t h = GetPredictedHero(data.mapHeroBattleNum(), data.iRoad());
        uint32_t role = data.iRoad();
        if (role >= 1 && role <= 5) {
            if (camp == data.iCamp())
                teamHeroes[role] = h;
            else
                enemyHeroes[role] = h;
        }
    }

    static const int roleOrder[] = {4, 3, 2, 1, 5};

    static int dbgDraftF = 0;
    if ((++dbgDraftF % 120) == 0) {
        LOGI("DRAFT dbg: count=%d camp=%d E=%u,%u,%u,%u,%u T=%u,%u,%u,%u,%u",
            dataCount, camp,
            enemyHeroes[4], enemyHeroes[3], enemyHeroes[2], enemyHeroes[1], enemyHeroes[5],
            teamHeroes[4], teamHeroes[3], teamHeroes[2], teamHeroes[1], teamHeroes[5]);
    }

    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.65f, 0.0f, 1.0f));
    ImGui::Text("Draft Prediction");
    ImGui::PopStyleColor();
    ImGui::Separator();
    ImGui::Dummy(ImVec2(0, 4));

    float iconSz = 24.0f;
    float enemyWidth = iconSz * 5 + 4 * 4;
    float teamStart = enemyWidth + 200;

    ImGui::Text("Enemy"); ImGui::SameLine(teamStart); ImGui::Text("Team");

    auto SlotIcon = [&](uint32_t heroId) {
        if (heroId != 0) {
            IconManagerInst.DrawHeroImage(heroId, iconSz);
        } else {
            ImVec2 p = ImGui::GetCursorScreenPos();
            float scaled = iconSz * NazgGUI::Get().getScale();
            ImGui::GetWindowDrawList()->AddText(
                ImVec2(p.x + (scaled - ImGui::CalcTextSize("-").x) * 0.5f,
                       p.y + (scaled - ImGui::CalcTextSize("-").y) * 0.5f),
                IM_COL32(128,128,128,255), "-");
            ImGui::Dummy(ImVec2(scaled, scaled));
        }
    };

    ImGui::Dummy(ImVec2(0, 2));
    for (int r = 0; r < 5; r++) {
        int role = roleOrder[r];
        SlotIcon(enemyHeroes[role]);
        if (r < 4) ImGui::SameLine(0, 4);
    }
    ImGui::SameLine(teamStart);
    for (int r = 0; r < 5; r++) {
        int role = roleOrder[r];
        SlotIcon(teamHeroes[role]);
        if (r < 4) ImGui::SameLine(0, 4);
    }
    ImGui::Dummy(ImVec2(0, 8));
}

void RoomInfo(bool team) {
    
    // Adjusted flags to ensure smooth borders and consistent sizing
    ImGuiTableFlags flags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_NoBordersInBodyUntilResize | ImGuiTableFlags_PadOuterX;
    
    if(ImGui::BeginTable(team ? "##TEAMINFO" : "##ENEMYINFO", 6, flags)) {
// Defined explicit layouts for the columns so they space out perfectly
        ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch, 2.0f);
        ImGui::TableSetupColumn("Role", ImGuiTableColumnFlags_WidthStretch, 1.5f);
        
        // INCREASE THESE VALUES: Changed from 50.0f/40.0f to 70.0f/55.0f
        ImGui::TableSetupColumn("Hero", ImGuiTableColumnFlags_WidthFixed, 70.0f);
        ImGui::TableSetupColumn("Spell", ImGuiTableColumnFlags_WidthFixed, 70.0f);
        
        ImGui::TableSetupColumn("Rank", ImGuiTableColumnFlags_WidthStretch, 1.5f);
        
        // INCREASE THIS VALUE: Changed from 40.0f to 55.0f
        ImGui::TableSetupColumn("Star", ImGuiTableColumnFlags_WidthFixed, 55.0f);
        
        // Push your premium theme colors for the table
        ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0.29f, 0.56f, 0.89f, 0.35f));
        ImGui::PushStyleColor(ImGuiCol_HeaderHovered, ImVec4(0.29f, 0.56f, 0.89f, 0.55f));
        ImGui::PushStyleColor(ImGuiCol_HeaderActive, ImVec4(0.29f, 0.56f, 0.89f, 0.75f));
        ImGui::PushStyleColor(ImGuiCol_TableHeaderBg, ImVec4(0.10f, 0.14f, 0.20f, 0.95f));
        ImGui::PushStyleColor(ImGuiCol_TableBorderStrong, ImVec4(0.20f, 0.30f, 0.45f, 0.8f));
        ImGui::PushStyleColor(ImGuiCol_TableBorderLight, ImVec4(0.12f, 0.18f, 0.28f, 0.5f));
        ImGui::PushStyleColor(ImGuiCol_TableRowBg, ImVec4(0.06f, 0.08f, 0.12f, 0.6f));
        ImGui::PushStyleColor(ImGuiCol_TableRowBgAlt, ImVec4(0.09f, 0.12f, 0.18f, 0.6f));
        
        ImGui::TableHeadersRow();
        ImGui::PopStyleColor(8);

        if(!ptrs.SystemDataClass) {
            ptrs.SystemDataClass = activeBackend().read<uintptr_t>(g_Module + SystemData_Class);
            if(!ptrs.SystemDataClass){
                LOGE("SystemDataClass error");
                ptrs.ResetPtrs();
                ImGui::EndTable();
                ImGui::PopStyleVar();
                return;
            }
        }
        
        if(!ptrs.SystemDataStaticFields) {
            ptrs.SystemDataStaticFields = activeBackend().read<uintptr_t>(ptrs.SystemDataClass + TypeInfo2StaticFields);
            if(!ptrs.SystemDataStaticFields) {
                LOGE("SystemDataStaticFields error");
                ptrs.ResetPtrs();
                ImGui::EndTable();
                ImGui::PopStyleVar();
                return;
            }
        }

        if(ptrs.SystemDataStaticFields) {
            g_uiID = activeBackend().read<uint64_t>(ptrs.SystemDataStaticFields + SystemData_m_uiID);
        }
        
        // Fresh-resolve: rooms replace the dict object, cached ptrs go stale-but-readable.
        ptrs.RoomPlayerInfoPtr = activeBackend().read<uintptr_t>(ptrs.SystemDataStaticFields + SystemData_m_RoomPlayerInfo);
        if(!ptrs.RoomPlayerInfoPtr) {
            LOGE("RoomPlayerInfoPtr error");
            ptrs.ResetPtrs();
            ImGui::EndTable();
            ImGui::PopStyleVar();
            return;
        }
        RoomPlayerInfoList = activeBackend().read<Dictionary<uint64_t, uintptr_t>>(ptrs.RoomPlayerInfoPtr);
        if(!RoomPlayerInfoList.isValid()) {
            LOGE("RoomPlayerInfoList error");
            ptrs.ResetPtrs();
            ImGui::EndTable();
            ImGui::PopStyleVar();
            return;
        }
        List<uintptr_t> currentRoomData = activeBackend().read<List<uintptr_t>>(RoomPlayerInfoList.getValue(RoomPlayerInfoList.getCount() - 1));
        if(!currentRoomData.ReadToBuffer(RoomBuffer, 10)) {
            LOGE("RoomBuffer error");
            ImGui::EndTable();
            ImGui::PopStyleVar();
            return;
        }
        int dataCount = currentRoomData.getSize();
        // Transient empty/garbage reads flash the table: reuse last good count,
        // give up only after a sustained empty (match over, room gone).
        static int lastGoodCount = 0;
        static int emptyStreak = 0;
        if (dataCount <= 0 || dataCount > 10) {
            if (++emptyStreak > 300) { lastGoodCount = 0; g_roomPlayerCount = 0; }
            dataCount = lastGoodCount;
        } else {
            emptyStreak = 0;
            lastGoodCount = dataCount;
        }
        if (dataCount > 10) dataCount = 10;
        g_roomPlayerCount = dataCount;

        // First pass: detect local player's camp
        myCamp = -1;
        for(int i = 0; i < dataCount && myCamp == -1; i++) {
            uintptr_t ptr = RoomBuffer[i];
            if(!ptr) continue;
            RoomData_t det = RoomData_t::Read(ptr);
            if (g_uiID == det.lUid() || g_uiID == det.bUid())
                myCamp = det.iCamp();
        }

        // Second pass: render
        DbgRoomFrame++;
        if ((DbgRoomFrame % 120) == 0) {
            LOGI("ROOM dbg: ptr=0x%llx count=%d list=%d myCamp=%d uid=%llu",
                (unsigned long long)ptrs.RoomPlayerInfoPtr, RoomPlayerInfoList.getCount(),
                currentRoomData.getSize(), myCamp, (unsigned long long)g_uiID);
            for (int di = 0; di < dataCount; di++) {
                uintptr_t rp = RoomBuffer[di];
                if (!rp) { LOGI("ROOM row %d: null", di); continue; }
                RoomData_t rd = RoomData_t::Read(rp);
                LOGI("ROOM row %d: camp=%d hero=%u nameLen=%d uid=%llu rank=%u road=%u spell=%d", di, (int)rd.iCamp(), rd.heroid(), (int)rd.sName().GetCString().length(), (unsigned long long)rd.lUid(), rd.uiRankLevel(), rd.iRoad(), rd.summonSkillId());
            }
        }
        for(int i = 0; i < dataCount; i++) {
            uintptr_t currentRoomPtr = RoomBuffer[i];
            if(!currentRoomPtr) {
                LOGI("currentRoomPtrNull at index: %d", i);
                continue;
            }
            RoomData_t data = RoomData_t::Read(currentRoomPtr);

            // Names tear while picks lock (object rebuilt mid-read): retry once,
            // then fall back to the last good name for this uid.
            std::string pName = data.sName().GetCString();
            if (pName.empty()) {
                data = RoomData_t::Read(currentRoomPtr);
                pName = data.sName().GetCString();
            }
            if (pName.empty()) {
                pName = LookupCachedName(data.lUid(), data.bUid());
            } else {
                StoreCachedName(data.lUid(), data.bUid(), pName);
            }
            // Stale slots fail the camp check; dark-window rows render as "-".
            if (data.iCamp() != 1 && data.iCamp() != 2) continue;
            if (pName.empty()) pName = "-";

            bool insert = team ? myCamp == data.iCamp() : myCamp != data.iCamp();
            if(myCamp != -1 && insert) {
                ImGui::TableNextRow();
                    
                    // Column 1: Name
                    ImGui::TableNextColumn();
                    ImGui::AlignTextToFramePadding(); 
                    ImGui::Text("%s", pName.c_str());
                    if(ImGui::IsItemClicked()) {
                        g_selectedPlayerIndex = i;
                        g_selectedPlayer = RoomData_t::Read(currentRoomPtr);
                        selectedTopHeroCount = GetTopHeroes(g_selectedPlayer.mapHeroBattleNum(), selectedTopHeroes, 10);
                        g_showPlayerDetailInRoom = true;
                    }
                    
                    // Column 2: Role
                    ImGui::TableNextColumn();
                    ImGui::AlignTextToFramePadding();
                    ImGui::Text("%s", GetRoleName(data.iRoad()));
                    
                    // Column 3: Hero Image
                    ImGui::TableNextColumn();
                    if (data.heroid() != 0)
                        IconManagerInst.DrawHeroImage(data.heroid());
                    else
                        ImGui::TextDisabled("-");
                    
                    // Column 4: Spell Image
                    ImGui::TableNextColumn();
                    IconManagerInst.DrawSpellImage(data.summonSkillId());
                    
                    // Column 5: Rank Image & Text
                    ImGui::TableNextColumn();
                    ImGui::BeginGroup();
                    IconManagerInst.DrawRankImage(data.uiRankLevel(), 30);
                    ImGui::SameLine(0, 5);
                    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5.0f); 
                    ImGui::Text("%s", GetRankTier(data.uiRankLevel()));
                    ImGui::EndGroup();
                    
                    // Column 6: Stars
                    ImGui::TableNextColumn();
                    ImGui::AlignTextToFramePadding();
                    int starNum = GetStarNumber(data.uiRankLevel());
                    if (starNum >= 0)
                        ImGui::Text("%d", starNum);
                    else
                        ImGui::Text("-");
                }

        }
        ImGui::EndTable();
    }
    ImGui::PopStyleVar();
}

const char *GetRankTier(int index) {
    // Warrior: indices 0-10
    if (index >= 0 && index <= 2) return tier[2];
    if (index >= 3 && index <= 6) return tier[1];
    if (index >= 7 && index <= 10) return tier[0];
    
    // Elite: indices 11-25
    if (index >= 11 && index <= 15) return tier[2];
    if (index >= 16 && index <= 20) return tier[1];
    if (index >= 21 && index <= 25) return tier[0];
    
    // Master: indices 26-45
    if (index >= 26 && index <= 30) return tier[3];
    if (index >= 31 && index <= 35) return tier[2];
    if (index >= 36 && index <= 40) return tier[1];
    if (index >= 41 && index <= 45) return tier[0];
    
    // Grandmaster: indices 46-75
    if (index >= 46 && index <= 51) return tier[4];
    if (index >= 52 && index <= 57) return tier[3];
    if (index >= 58 && index <= 63) return tier[2];
    if (index >= 64 && index <= 69) return tier[1];
    if (index >= 70 && index <= 75) return tier[0];
    
    // Epic: indices 76-105
    if (index >= 76 && index <= 81) return tier[4];
    if (index >= 82 && index <= 87) return tier[3];
    if (index >= 88 && index <= 93) return tier[2];
    if (index >= 94 && index <= 99) return tier[1];
    if (index >= 100 && index <= 105) return tier[0];
    
    // Legend: indices 106-135
    if (index >= 106 && index <= 111) return tier[4];
    if (index >= 112 && index <= 117) return tier[3];
    if (index >= 118 && index <= 123) return tier[2];
    if (index >= 124 && index <= 129) return tier[1];
    if (index >= 130 && index <= 135) return tier[0];

    if(index > 135) {
        int Star = index - 136;
        // static char buff[32];
        // sprintf(buff, "%d", Star);
        // return buff;
        if (Star <= 24) {
            return tier[5];
        }
        if (Star <= 49) {
            return tier[6];
        }
        if (Star <= 99) {
            return tier[7];
        }
        if(Star >= 100) {
            return tier[8];
        }
    }
    
    return "";
}

int GetStarNumber(int index) {
    // Warrior: indices 0-10
    if (index >= 0 && index <= 2) return index + 1;      // 1, 2, 3
    if (index >= 3 && index <= 6) return index - 3;      // 0, 1, 2, 3
    if (index >= 7 && index <= 10) return index - 7;     // 0, 1, 2, 3
    
    // Elite: indices 11-25
    if (index >= 11 && index <= 15) return index - 11;   // 0, 1, 2, 3, 4
    if (index >= 16 && index <= 20) return index - 16;   // 0, 1, 2, 3, 4
    if (index >= 21 && index <= 25) return index - 21;   // 0, 1, 2, 3, 4
    
    // Master: indices 26-45
    if (index >= 26 && index <= 30) return index - 26;   // 0, 1, 2, 3, 4
    if (index >= 31 && index <= 35) return index - 31;   // 0, 1, 2, 3, 4
    if (index >= 36 && index <= 40) return index - 36;   // 0, 1, 2, 3, 4
    if (index >= 41 && index <= 45) return index - 41;   // 0, 1, 2, 3, 4
    
    // Grandmaster: indices 46-75
    if (index >= 46 && index <= 51) return index - 46;   // 0, 1, 2, 3, 4, 5
    if (index >= 52 && index <= 57) return index - 52;   // 0, 1, 2, 3, 4, 5
    if (index >= 58 && index <= 63) return index - 58;   // 0, 1, 2, 3, 4, 5
    if (index >= 64 && index <= 69) return index - 64;   // 0, 1, 2, 3, 4, 5
    if (index >= 70 && index <= 75) return index - 70;   // 0, 1, 2, 3, 4, 5
    
    // Epic: indices 76-105
    if (index >= 76 && index <= 81) return index - 76;   // 0, 1, 2, 3, 4, 5
    if (index >= 82 && index <= 87) return index - 82;   // 0, 1, 2, 3, 4, 5
    if (index >= 88 && index <= 93) return index - 88;   // 0, 1, 2, 3, 4, 5
    if (index >= 94 && index <= 99) return index - 94;   // 0, 1, 2, 3, 4, 5
    if (index >= 100 && index <= 105) return index - 100; // 0, 1, 2, 3, 4, 5
    
    // Legend: indices 106-135
    if (index >= 106 && index <= 111) return index - 106; // 0, 1, 2, 3, 4, 5
    if (index >= 112 && index <= 117) return index - 112; // 0, 1, 2, 3, 4, 5
    if (index >= 118 && index <= 123) return index - 118; // 0, 1, 2, 3, 4, 5
    if (index >= 124 && index <= 129) return index - 124; // 0, 1, 2, 3, 4, 5
    if (index >= 130 && index <= 135) return index - 130; // 0, 1, 2, 3, 4, 5

    if(index > 135) {
        int Star = index - 136;
        return Star;
    }
    
    return -1; // Invalid index

}


#endif //NAZG_ROOMINFO_H
