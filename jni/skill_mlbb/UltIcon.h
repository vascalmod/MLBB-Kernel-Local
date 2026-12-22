#ifndef NAZG_ULT_ICON_H
#define NAZG_ULT_ICON_H

#include "imgui.h"
#include <unordered_map>
#include <GLES3/gl3.h>
#include "stb_image.h"
#include "UltIcons.h"

// Runtime GL textures for ult (skill3/skill4) icons, subset registry.
namespace UltIcon {
inline std::unordered_map<long long, ImTextureID>& Cache() {
    static std::unordered_map<long long, ImTextureID> c;
    return c;
}

inline ImTextureID Get(int heroId, int skillIdx) {
    long long key = ((long long)heroId << 32) | (unsigned int)skillIdx;
    auto& cache = Cache();
    auto it = cache.find(key);
    if (it != cache.end()) return it->second;
    for (int i = 0; i < TOTAL_ULT_ICONS; i++) {
        if (ULT_ICON_REGISTRY[i].heroId != heroId || ULT_ICON_REGISTRY[i].skillIdx != skillIdx) continue;
        int w, h, ch;
        unsigned char* px = stbi_load_from_memory(ULT_ICON_REGISTRY[i].data,
                                                 (int)ULT_ICON_REGISTRY[i].len, &w, &h, &ch, 4);
        if (!px) return nullptr;
        GLuint tex = 0;
        glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_2D, tex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
        stbi_image_free(px);
        ImTextureID id = (ImTextureID)(intptr_t)tex;
        cache[key] = id;
        return id;
    }
    return nullptr;
}
} // namespace UltIcon

#endif
