#ifndef NAZG_GAME_SDK_H
#define NAZG_GAME_SDK_H

#include <string>
#include <vector>
#include <cstring>

// Blob readers. Every field offset is a local compile-time constant from
// Offsets.h — no struct overlay, no pad arrays, no static_asserts. One driver
// bulk read per entity (sized via __size keys), getters read the local copy.

struct il2cpp_string_t {
    uintptr_t thiz;

    struct sMonoStr
    {
        uintptr_t clazz;
        uintptr_t monitor;
        int length;
        char16_t wstr[0xFF];
    };

    int getLength()
    {
        return activeBackend().read<int>(thiz + offsetof(sMonoStr, length));
    }

    std::string GetCString()
    {
        auto mstr = activeBackend().read<sMonoStr>(thiz);
        char str[255];
        utf16_to_utf8(mstr.wstr, str, 255);
        return std::string(str);
    }
};

// Raw byte blob with typed getters.
struct Blob {
    std::vector<uint8_t> b;
    bool valid = false;

    static Blob Read(uintptr_t addr, size_t size) {
        Blob o;
        if (!addr || !size || size > 0x2000) return o;
        o.b.resize(size);
        if (!activeBackend().read(addr, o.b.data(), size)) return Blob{};
        o.valid = true;
        return o;
    }

    template <typename T>
    T get(uint64_t off) const {
        T v{};
        if (off + sizeof(T) <= b.size()) memcpy(&v, b.data() + off, sizeof(T));
        return v;
    }
};

struct RoomData_t {
    Blob blob;

    static RoomData_t Read(uintptr_t addr) {
        RoomData_t o;
        o.blob = Blob::Read(addr, RoomData__size);
        return o;
    }
    bool isValid() const { return blob.valid; }
    uint64_t lUid() const { return blob.get<uint64_t>(RoomData_lUid); }
    uint64_t bUid() const { return blob.get<uint64_t>(RoomData_bUid); }
    uint32_t iCamp() const { return blob.get<uint32_t>(RoomData_iCamp); }
    uint32_t iPos() const { return blob.get<uint32_t>(RoomData_iPos); }
    uintptr_t sNamePtr() const { return blob.get<uintptr_t>(RoomData_sName); }
    il2cpp_string_t sName() const { return il2cpp_string_t{sNamePtr()}; }
    uint32_t heroid() const { return blob.get<uint32_t>(RoomData_heroid); }
    uint32_t heroskin() const { return blob.get<uint32_t>(RoomData_heroskin); }
    uint32_t uiZoneId() const { return blob.get<uint32_t>(RoomData_uiZoneId); }
    int32_t summonSkillId() const { return blob.get<int32_t>(RoomData_summonSkillId); }
    uint32_t uiRankLevel() const { return blob.get<uint32_t>(RoomData_uiRankLevel); }
    uint32_t iRoad() const { return blob.get<uint32_t>(RoomData_iRoad); }
    uint32_t iMythPoint() const { return blob.get<uint32_t>(RoomData_iMythPoint); }
    uintptr_t mapHeroBattleNum() const { return blob.get<uintptr_t>(RoomData_mapHeroBattleNum); }
    uintptr_t vCurSeasonRealRoadInfo() const {
        return blob.get<uintptr_t>(RoomData_vCurSeasonRealRoadInfo);
    }
};

struct PlayerRealRoadInfo_t {
    Blob blob;

    static PlayerRealRoadInfo_t Read(uintptr_t addr) {
        PlayerRealRoadInfo_t o;
        o.blob = Blob::Read(addr, PlayerRealRoadInfo__size);
        return o;
    }
    uint32_t iRealRoad() const { return blob.get<uint32_t>(PlayerRealRoadInfo_iRealRoad); }
    uint32_t iTotalNum() const { return blob.get<uint32_t>(PlayerRealRoadInfo_iTotalNum); }
    uint32_t iWinNum() const { return blob.get<uint32_t>(PlayerRealRoadInfo_iWinNum); }
};

struct CData_Hero_Element_t {
    uintptr_t thiz = 0;

    int m_ID() const { return activeBackend().read<int>(thiz + CData_Hero_Element_m_ID); }
    il2cpp_string_t m_mName() const {
        return il2cpp_string_t{activeBackend().read<uintptr_t>(thiz + CData_Hero_Element_m_mName)};
    }
};

struct CoolDownData {
    Blob blob;

    static CoolDownData Read(uintptr_t addr) {
        CoolDownData o;
        o.blob = Blob::Read(addr, CoolDownData__size);
        return o;
    }
    int32_t iSpellID() const { return blob.get<int32_t>(CoolDownData_iSpellID); }
    int32_t uiCoolTime() const { return blob.get<int32_t>(CoolDownData_uiCoolTime); }
    int32_t originalMaxCdTime() const { return blob.get<int32_t>(CoolDownData_originalMaxCdTime); }
    uint32_t uiStartTime() const { return blob.get<uint32_t>(CoolDownData_uiStartTime); }
    bool m_isCoolDown() const { return blob.get<bool>(CoolDownData_m_isCoolDown); }

    int getCD(uint32_t currentTime) const {
        uint endTime = uiStartTime() + (uint)uiCoolTime();
        int ret = (int)(endTime - currentTime + 999) / 1000;
        if (ret > 150 || ret < 0) return 0;
        return ret;
    }

    // Raw remaining ms, uncapped/unsigned-clamped — display + ratio math, not
    // the boolean gate. Returns 0 when the spell is ready or the entry is dead.
    int remainingMs(uint32_t currentTime) const {
        int64_t end = (int64_t)uiStartTime() + (int64_t)(uint)uiCoolTime();
        int64_t rem = end - (int64_t)currentTime;
        return rem > 0 ? (int)rem : 0;
    }
};

struct ShowCoolDownComp_t {
    uintptr_t thiz = 0;

    Dictionary<int32_t, uintptr_t> getCooldowns() const {
        uintptr_t cdPtr = activeBackend().read<uintptr_t>(thiz + ShowCoolDownComp__dicCD);
        if (cdPtr) return activeBackend().read<Dictionary<int32_t, uintptr_t>>(cdPtr);
        return Dictionary<int32_t, uintptr_t>{};
    }
};

// Recall audit: ShowSkillComp is a direct Instance field of ShowEntity
// (dump f_ShowEntity_m_SkillComp = 0xF0). Field offsets below are
// dump-verified (dump.cs ShowSkillComp / ShowSkillBase); server table
// fallbacks apply (keys published in the 107-key row).
struct ShowSkillCompReader {
    uintptr_t thiz = 0;
    bool valid() const { return thiz != 0; }
    uint32_t curSkillId() const {
        return valid() ? activeBackend().read<uint32_t>(thiz + ShowSkillComp_m_uCurSkillId) : 0;
    }
    uintptr_t curSkill() const {
        return valid() ? activeBackend().read<uintptr_t>(thiz + ShowSkillComp_curSkill) : 0;
    }
    int skillId(uintptr_t skill) const {
        return skill ? activeBackend().read<int>(skill + ShowSkillBase_m_skillId) : 0;
    }
    int skillLevel(uintptr_t skill) const {
        return skill ? activeBackend().read<int>(skill + ShowSkillBase_m_level) : 0;
    }
    bool singStart(uintptr_t skill) const {
        return skill ? activeBackend().read<bool>(skill + ShowSkillBase_m_bSingStart) : false;
    }
    bool singOver(uintptr_t skill) const {
        return skill ? activeBackend().read<bool>(skill + ShowSkillBase_m_bSingOver) : false;
    }
    bool finished(uintptr_t skill) const {
        return skill ? activeBackend().read<bool>(skill + ShowSkillBase_m_bFinish) : false;
    }
    float singTime(uintptr_t skill) const {
        return skill ? activeBackend().read<float>(skill + ShowSkillBase_singTime) : 0.0f;
    }
    uintptr_t skillData(uintptr_t base) const {
        return base ? activeBackend().read<uintptr_t>(base + ShowSkillBase_m_SkillData) : 0;
    }
    // SkillRef is an inline struct: ShowSkillData+0x10 holds m_orig ptr at +0x0.
    uintptr_t skillElement(uintptr_t data) const {
        if (!data) return 0;
        uintptr_t orig = activeBackend().read<uintptr_t>(data + ShowSkillData_config + SkillRef_m_orig);
        return orig;
    }
    // Table hero-level gate for a skill (CData_Skill_Element.m_NeedLevel):
    // ult = 4, basic skills = 1. Returns -1 when the chain read fails.
    int skillNeedLevel(uintptr_t base) const {
        uintptr_t data = skillData(base);
        uintptr_t elem = skillElement(data);
        if (!elem) return -1;
        return activeBackend().read<int>(elem + CData_Skill_Element_m_NeedLevel);
    }
};

struct ShowEntity_t {
    Blob blob;

    static ShowEntity_t Read(uintptr_t addr) {
        ShowEntity_t o;
        o.blob = Blob::Read(addr, ShowEntity__size);
        return o;
    }
    bool isValid() const { return blob.valid; }
    bool IsSoldier() const { return blob.get<bool>(ShowEntity_m_IsSoldier); }
    int m_iType() const { return blob.get<int>(ShowEntity_m_iType); }
    bool IsPlayer() const { return blob.get<bool>(ShowEntity_IsPlayer); }
    bool m_bDeath() const { return blob.get<bool>(ShowEntity_m_bDeath); }
    int m_EntityCampType() const { return blob.get<int>(ShowEntity_m_EntityCampType); }
    ShowCoolDownComp_t m_ShowCoolDownComp() const {
        return ShowCoolDownComp_t{blob.get<uintptr_t>(ShowEntity_m_ShowCoolDownComp)};
    }
    uint32_t m_uGuid() const { return blob.get<uint32_t>(ShowEntity_m_uGuid); }
    int m_ID() const { return blob.get<int>(ShowEntity_m_ID); }
    int m_Level() const { return blob.get<int>(ShowEntity_m_Level); }
    int m_Hp() const { return blob.get<int>(ShowEntity_m_Hp); }
    int m_HpMax() const { return blob.get<int>(ShowEntity_m_HpMax); }
    bool m_bSelf() const { return blob.get<bool>(ShowEntity_m_bSelf); }
    Vector3 m_vCachePosition() const { return blob.get<Vector3>(ShowEntity_m_vCachePosition); }
    bool m_bSameCampType() const { return blob.get<bool>(ShowEntity_m_bSameCampType); }
    bool bShowEntityLayer() const { return blob.get<bool>(ShowEntity_bShowEntityLayer); }
    // Self Visible Check: fog-of-war vision state (Svr; fallbacks = dump 2.2.38.1258.1).
    double m_EyeRange() const { return blob.get<double>(ShowEntity_m_EyeRange); }
    int m_iGrassId() const { return blob.get<int>(ShowEntity_m_iGrassId); }
    bool m_bCanBeSeenInGrass() const { return blob.get<bool>(ShowEntity_m_bCanBeSeenInGrass); }
    bool m_bRendererVisible() const { return blob.get<bool>(ShowEntity_m_bRendererVisible); }
    bool IsTower() const { return blob.get<bool>(ShowEntity_IsTower); }
    bool IsBuilding() const { return blob.get<bool>(ShowEntity_IsBuilding); }
    uintptr_t m_BuffComp() const { return blob.get<uintptr_t>(ShowEntity_m_BuffComp); }
    uintptr_t m_skillEyeList() const { return blob.get<uintptr_t>(ShowEntity_m_skillEyeList); }
    bool m_bUnityMinimapVisible() const { return blob.get<bool>(ShowEntity_m_bUnityMinimapVisible); }
    // Selena Abyssal Trap (Skill 1): traps are ShowSummons entries; owner guid
    // links back to the casting Selena (dump 2.2.38.1258.1 fallbacks).
    // NOTE (Selena trap): m_SummonsType 0x938 / m_uOwnerGuid 0x958 live BEYOND
    // ShowEntity__size 0x900 — blob.get would silently return 0. Read them via
    // activeBackend().read<T>(ptr + offset) directly instead (see hack.h).
    bool IsSummons() const { return blob.get<bool>(ShowEntity_IsSummons); }
    bool heroSummons() const { return blob.get<bool>(ShowEntity_heroSummons); }

    bool isRealMonster() const {
        int id = m_ID();
        return id == 2002 || id == 2003 || id == 2192 || id == 2004 || id == 2005 || id == 2006 || id == 2008 ||
               id == 2009 || id == 2011 || id == 2012 || id == 2013 || id == 2056 || id == 2058 || id == 2059;
    }

    const char* getMonsterName() const {
        switch (m_ID()) {
            case 2002: return "Lord";
            case 2003: return "Turtle";
            case 2192: return "Healing Turtle";
            case 2004: return "Fiend";
            case 2005: return "Serpent";
            case 2006: return "Scaled Lizard";
            case 2008: return "Crammer";
            case 2009: return "Rockursa";
            case 2011: return "Crab";
            case 2012: return "Serpent's kid";
            case 2013: return "Crab";
            case 2056: return "Lithowanderer";
            case 2059: return "Crammer";
            case 2058: return "Lithowanderer";
            default: return "";
        }
    }

    inline bool isTurtle() const { return m_ID() == 2003; }
    inline bool isHealingTurtle() const { return m_ID() == 2192; }
    inline bool isLord() const { return m_ID() == 2002; }
};


        static const char* kHeroNames[] = {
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

inline const char* HeroNameById(int id) {
    const int n = (int)(sizeof(kHeroNames) / sizeof(kHeroNames[0]));
    if (id < 0 || id >= n) return kHeroNames[0];
    return kHeroNames[id];
}


struct ShowPlayer_t {
    Blob blob;

    static ShowPlayer_t Read(uintptr_t addr) {
        ShowPlayer_t o;
        o.blob = Blob::Read(addr, ShowPlayer__size);
        return o;
    }
    bool isValid() const { return blob.valid; }
    // Entity part (same layout, wider blob).
    bool IsSoldier() const { return blob.get<bool>(ShowEntity_m_IsSoldier); }
    int m_iType() const { return blob.get<int>(ShowEntity_m_iType); }
    bool IsPlayer() const { return blob.get<bool>(ShowEntity_IsPlayer); }
    bool m_bDeath() const { return blob.get<bool>(ShowEntity_m_bDeath); }
    int m_EntityCampType() const { return blob.get<int>(ShowEntity_m_EntityCampType); }
    ShowCoolDownComp_t m_ShowCoolDownComp() const {
        return ShowCoolDownComp_t{blob.get<uintptr_t>(ShowEntity_m_ShowCoolDownComp)};
    }
    uint32_t m_uGuid() const { return blob.get<uint32_t>(ShowEntity_m_uGuid); }
    int m_ID() const { return blob.get<int>(ShowEntity_m_ID); }
    int m_Level() const { return blob.get<int>(ShowEntity_m_Level); }
    int m_Hp() const { return blob.get<int>(ShowEntity_m_Hp); }
    int m_HpMax() const { return blob.get<int>(ShowEntity_m_HpMax); }
    bool m_bSelf() const { return blob.get<bool>(ShowEntity_m_bSelf); }
    Vector3 m_vCachePosition() const { return blob.get<Vector3>(ShowEntity_m_vCachePosition); }
    bool m_bSameCampType() const { return blob.get<bool>(ShowEntity_m_bSameCampType); }
    bool bShowEntityLayer() const { return blob.get<bool>(ShowEntity_bShowEntityLayer); }
    // Self Visible Check: fog-of-war vision state (Svr; fallbacks = dump 2.2.38.1258.1).
    double m_EyeRange() const { return blob.get<double>(ShowEntity_m_EyeRange); }
    int m_iGrassId() const { return blob.get<int>(ShowEntity_m_iGrassId); }
    bool m_bCanBeSeenInGrass() const { return blob.get<bool>(ShowEntity_m_bCanBeSeenInGrass); }
    bool m_bRendererVisible() const { return blob.get<bool>(ShowEntity_m_bRendererVisible); }
    bool IsTower() const { return blob.get<bool>(ShowEntity_IsTower); }
    bool IsBuilding() const { return blob.get<bool>(ShowEntity_IsBuilding); }
    uintptr_t m_BuffComp() const { return blob.get<uintptr_t>(ShowEntity_m_BuffComp); }
    uintptr_t m_skillEyeList() const { return blob.get<uintptr_t>(ShowEntity_m_skillEyeList); }
    bool m_bUnityMinimapVisible() const { return blob.get<bool>(ShowEntity_m_bUnityMinimapVisible); }
    bool IsSummons() const { return blob.get<bool>(ShowEntity_IsSummons); }
    bool heroSummons() const { return blob.get<bool>(ShowEntity_heroSummons); }
    uintptr_t m_EquipComp() const { return blob.get<uintptr_t>(ShowEntity_m_EquipComp); }
    ShowSkillCompReader m_SkillComp() const {
        return ShowSkillCompReader{blob.get<uintptr_t>(ShowEntity_m_SkillComp)};
    }
    // Player part.
    CData_Hero_Element_t m_Config() const {
        return CData_Hero_Element_t{blob.get<uintptr_t>(ShowPlayer_m_Config)};
    }
    int m_iSummonSkillId() const { return blob.get<int>(ShowPlayer_m_iSummonSkillId); }
    int m_killNum() const { return blob.get<int>(ShowPlayer_m_killNum); }
    int m_assistNum() const { return blob.get<int>(ShowPlayer_m_assistNum); }
    int m_KillWildTimes() const { return blob.get<int>(ShowPlayer_m_KillWildTimes); }

    const char* getName() {
        return HeroNameById(m_ID());
    }

    inline uint32_t GetRetriDamage(uint32_t battleTimeMs) const { return 1000u + 200u * (battleTimeMs / 60000u); }
};

struct BattleManager_t {
    Blob blob;

    static BattleManager_t Read(uintptr_t addr) {
        BattleManager_t o;
        o.blob = Blob::Read(addr, BattleManager__size);
        return o;
    }
    uintptr_t m_LocalPlayerShow() const { return blob.get<uintptr_t>(BattleManager_m_LocalPlayerShow); }
    uintptr_t m_LocalShowPlayers() const {
        return blob.get<uintptr_t>(BattleManager_m_LocalShowPlayers);
    }
    uintptr_t m_dicPlayerShow() const { return blob.get<uintptr_t>(BattleManager_m_dicPlayerShow); }
    uintptr_t m_ShowPlayers() const { return blob.get<uintptr_t>(BattleManager_m_ShowPlayers); }
    uintptr_t m_ShowMonsters() const { return blob.get<uintptr_t>(BattleManager_m_ShowMonsters); }
};

#endif // NAZG_GAME_SDK_H
