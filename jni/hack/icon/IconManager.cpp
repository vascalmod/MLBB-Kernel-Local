#include "IconManager.h"

void IconManager::writeToFile(std::string path, std::string buffer) const {
    std::ofstream os(path, std::ios::trunc);
    os << buffer;
    os.close();
}

IconManager::Icon *IconManager::getHeroIconData(int heroId) const {
    if(heroId < 0 || heroId >= TOTAL_HERO_ICON) return m_HeroIcons[0];
    
    switch(heroId) {
        case 9995:
            return m_HeroIcons[18];
        case 9996:
            return m_HeroIcons[16];
        case 9997:
            return m_HeroIcons[6];
        case 9998:
            return m_HeroIcons[16];
        case 9999:
            return m_HeroIcons[18];
        default:
            return m_HeroIcons[heroId];
	}
}

IconManager::Icon *IconManager::getSpellconData(int spellId) const {
    static Icon s_emptyIcon{};
    switch(spellId) {
        case 20060:
            return m_SpellIcons[1];
        case 20160:
            return m_SpellIcons[2];
        case 20150:
            return m_SpellIcons[3];
        case 20140:
            return m_SpellIcons[4];
        case 20100:
            return m_SpellIcons[5];
        case 20030:
            return m_SpellIcons[6];
        case 20070:
            return m_SpellIcons[7];
        case 20080:
            return m_SpellIcons[8];
        case 20020:
            return m_SpellIcons[9];
        case 20050:
            return m_SpellIcons[10];
        case 20040:
            return m_SpellIcons[11];
        case 20190:
            return m_SpellIcons[12];
        default:
            return &s_emptyIcon;
	}
    
}

IconManager::Icon *IconManager::getRankIconData(int rankLevel) const {
    if (rankLevel <= 136) {
        if (rankLevel <= 11) {
            return m_RankIcons[1];
        }
        if (rankLevel < 27) {
            return m_RankIcons[2];
        }
        if (rankLevel < 47) {
            return m_RankIcons[3];
        }
        if (rankLevel < 77) {
            return m_RankIcons[4];
        }
        if (rankLevel < 107) {
            return m_RankIcons[5];
        }
        return m_RankIcons[6];
    } else {
        int Star = rankLevel - 136;
        if (Star <= 24) {
            return m_RankIcons[7];
        }
        if (Star <= 49) {
            return m_RankIcons[8];
        }
        if (Star <= 99) {
            return m_RankIcons[9];
        }
        return m_RankIcons[10];
    }
    return m_RankIcons[0];
}

IconManager::Icon *IconManager::LoadTexture(Icon *tex, void *pixel_data) {
    auto tex_data = new Icon();
    tex_data->width = tex->width;
    tex_data->height = tex->height;
    tex_data->channels = tex->channels;

    GLuint textureId;
    glGenTextures(1, &textureId);
    glBindTexture(GL_TEXTURE_2D, textureId);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, tex_data->width, tex_data->height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixel_data);
    tex_data->DS = (void *) (intptr_t) textureId;
    return tex_data;
}

IconManager::Icon *IconManager::LoadTextureData(const std::function<unsigned char *(Icon *)> &loadFunc) {
    Icon tex_data{};

    tex_data.channels = 4;
    unsigned char *image_data = loadFunc(&tex_data);
    if (image_data == nullptr)
        return nullptr;

    auto result = LoadTexture(&tex_data, image_data);

    stbi_image_free(image_data);

    return result;
}

IconManager::Icon *IconManager::LoadTextureFromFile(const char *filepath) {
    return LoadTextureData([filepath](Icon *tex_data) {
        return stbi_load(filepath, &tex_data->width, &tex_data->height, nullptr, tex_data->channels);
    });
}

// Decode embedded base64 directly in memory. The old file round-trip wrote
// "0", "1", ... into the process CWD, which silently fails when the CWD is not
// writable and leaves hero/spell/rank icons null.
IconManager::Icon *IconManager::LoadBase64Icon(const char *data) {
    if (!data || data[0] == '\0') return nullptr;
    std::string bytes = base64::from_base64(data);
    if (bytes.empty()) return nullptr;
    return LoadTextureData([&bytes](Icon *tex_data) {
        int channels = 0;
        return stbi_load_from_memory(
            reinterpret_cast<const stbi_uc *>(bytes.data()), (int)bytes.size(),
            &tex_data->width, &tex_data->height, &channels, 4);
    });
}

void IconManager::LoadHeroIcons() {

    if(m_bHeroIconsLoaded) return;

    for(int i = 0; i < TOTAL_HERO_ICON; i++)
        m_HeroIcons[i] = LoadBase64Icon(HeroIconDataList[i]);

    m_bHeroIconsLoaded = true;
}

void IconManager::LoadSpellIcons() {

    if(m_bSpellIconsLoaded) return;

    for(int i = 0; i < TOTAL_SPELL_ICON; i++)
        m_SpellIcons[i] = LoadBase64Icon(SpellIconDataList[i]);

    m_bSpellIconsLoaded = true;
}

void IconManager::LoadRankIcons() {

    if(m_bRankIconsLoaded) return;

    for(int i = 0; i < TOTAL_RANK_ICON; i++)
        m_RankIcons[i] = LoadBase64Icon(RankIconDataList[i]);

    m_bRankIconsLoaded = true;
}

void IconManager::DrawHeroImage(int heroid, float size) {
    Icon *icon = getHeroIconData(heroid);
    if(icon == nullptr) return;

    Vector2 iconSize = size <= 0.0f ? Vector2((float)icon->width, (float)icon->height) : Vector2(size, size);
    ImGui::Image((void*)(intptr_t)icon->DS, ImVec2(iconSize.X, iconSize.Y) * NazgGUI::Get().getScale());
}

void IconManager::DrawHeroIcon(ImDrawList *draw, Vector2 position, int HeroID, int Hp, int HpMax, int Size, int HealthThin) {
    if (Hp <= 0 || HpMax <= 0) return;

    Icon *icon = getHeroIconData(HeroID);
    if(icon == nullptr) return;

    float a_max = 2.0f * 3.14159265359f;
    float radius = Size * NazgGUI::Get().getScale() / 2.0f;
    float offset = 0.121f;

    ImVec2 topLeft = ImVec2(position.x - (Size * NazgGUI::Get().getScale()) + radius + offset, position.y - (Size * NazgGUI::Get().getScale()) + radius + offset);
    ImVec2 bottomRight = ImVec2(position.x + (Size * NazgGUI::Get().getScale()) - radius - offset, position.y + (Size * NazgGUI::Get().getScale()) - radius - offset);

    draw->AddImageRounded(icon->DS, topLeft,bottomRight, ImVec2(0, 0), ImVec2(1, 1), IM_COL32(255, 255, 255, 255), 25.0f);

    float angleStart = -(a_max / 4.0f);
    float angleEnd = angleStart + (a_max * Hp / HpMax);

    draw->PathArcTo(ImVec2(position.x, position.y), radius, angleStart, angleEnd);
    draw->PathStroke(IM_COL32(230, 51, 128, 255),  ImDrawFlags_None, HealthThin);
}

void IconManager::DrawSpellImage(int spellid, float size) {
    Icon *icon = getSpellconData(spellid);
    if(icon == nullptr) return;

    Vector2 iconSize = size <= 0.0f ? Vector2((float)icon->width, (float)icon->height) : Vector2(size, size);
    ImGui::Image((void*)(intptr_t)icon->DS, ImVec2(iconSize.X, iconSize.Y) * NazgGUI::Get().getScale());
}

ImTextureID IconManager::GetSpellTexture(int spellId) {
    Icon *icon = getSpellconData(spellId);
    if (!icon || !icon->DS) return (ImTextureID)0;
    return (ImTextureID)(intptr_t)icon->DS;
}

void IconManager::DrawRankImage(int ranklevel, float size) {
    Icon *icon = getRankIconData(ranklevel);
    if(icon->DS == nullptr) return;

    Vector2 iconSize = size <= 0.0f ? Vector2((float)icon->width, (float)icon->height) : Vector2(size, size);
    ImGui::Image((void*)(intptr_t)icon->DS, ImVec2(iconSize.X, iconSize.Y) * NazgGUI::Get().getScale());
}