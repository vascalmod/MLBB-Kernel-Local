#ifndef ICON_MANAGER_H
#define ICON_MANAGER_H

#include <fstream>
#include <GLES3/gl3.h>
#include <imgui.h>

#include "stb_image.h"
#include "../Singleton.h"
#include "base64.hpp"
#include "HeroIconDataList.h"
#include "SpellIconDataList.h"
#include "RankIconDataList.h"
#include "Vector2.hpp"
#include "NazgGUI.h"

#define TOTAL_HERO_ICON  sizeof(HeroIconDataList) / sizeof(HeroIconDataList[0])
#define TOTAL_SPELL_ICON sizeof(SpellIconDataList) / sizeof(SpellIconDataList[0])
#define TOTAL_RANK_ICON  sizeof(RankIconDataList) / sizeof(RankIconDataList[0])

class IconManager : public Singleton<IconManager> {
    friend class Singleton<IconManager>;

public:
    struct Icon {
        void *DS = nullptr;
        int width = 0;
        int height = 0;
        int channels = 0;

        Icon() = default;

        Icon(Icon &other) = default;
    };

private:
    
    Icon *m_HeroIcons[TOTAL_HERO_ICON];
    Icon *m_SpellIcons[TOTAL_SPELL_ICON];
    Icon *m_RankIcons[TOTAL_RANK_ICON];

    bool m_bHeroIconsLoaded = false;
    bool m_bSpellIconsLoaded = false;
    bool m_bRankIconsLoaded = false;

    IconManager(){
        
    }

    void writeToFile(std::string path, std::string buffer) const;
    Icon *getHeroIconData(int heroId) const;
    Icon *getSpellconData(int spellId) const;
    Icon *getRankIconData(int rankLevel) const;

    Icon *LoadTexture(Icon *tex, void *pixel_data);
    Icon *LoadBase64Icon(const char *data);

public:

    Icon *LoadTextureData(const std::function<unsigned char *(Icon *)> &loadFunc);
    Icon *LoadTextureFromFile(const char *filepath);

    void LoadHeroIcons();
    void LoadSpellIcons();
    void LoadRankIcons();

    void DrawHeroImage(int heroid, float size = 40.0f);
    
    void DrawHeroIcon(ImDrawList *draw, Vector2 position, int HeroID, int Hp, int HpMax, int Size = 39, int HealthThin = 3);
    
    void DrawSpellImage(int heroid, float size = 40.0f);
    ImTextureID GetSpellTexture(int spellId);
    
    void DrawRankImage(int heroid, float size = 40.0f);

};

#endif // ICON_MANAGER_H