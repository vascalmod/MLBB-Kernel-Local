#include "Includes/Logger.h"
#include "Includes/Macros.h"
#include "Includes/obfuscate.h"
#include "Includes/Utils.h"
#include "ImGui/Call_ImGui.h"
#include "IL2CppSDKGenerator/BasicStructs/Call_BasicStructs.h"
#include "IL2CppSDKGenerator/IL2Cpp/Call_IL2Cpp.h"
#include "Hacks/Hacks.h"
#include "IL2CppSDKGenerator/KittyMemory/MemoryPatch.h"
#include "foxcheats/include/ScanEngine.hpp"
#include "FTools/Iconcpp.h"
#include "FTools/Font.h"
#include "FTools/Icon.h"
#include <sys/stat.h>
#include <dirent.h>
#include <unistd.h>
#include <string>
#include <cstring>
#include <jni.h>
#include <pthread.h>
#include <stdio.h>
#include <android/log.h>
#include <iostream>
#include <fstream>
#include <array>
#include <unordered_map>
#include <thread>
#include <chrono>
#include "ImGui/stb_image.h"
#define STB_IMAGE_IMPLEMENTATION
#include "NotaFiles/Fields.h"
#include "NotaFiles/NotaLoaded.h"
#include "NotaFiles/LogoNew.h"
#include "NotaFiles/LogoIcon.h"
#include "NotaFiles/LogoGarena.h"
#include "NotaFiles/NotaOffsets.h"
#include "oxorany/source/oxorany.h"
#include "oxorany/source/oxorany.cpp"
#include "oxorany/source/oxorany_include.h"
#include "Noctivagous/StrEnc.h"
#include "Noctivagous/json.hpp"
#include "Noctivagous/md5.h"
#include "curl/curl.h"
#include "HideProcess/ProcessHide.h"
#include <sys/system_properties.h>
#include <sys/sysinfo.h>
#include <set>
#include <map>
#include <vector>
#include <numeric>
#include <algorithm> 
#include <atomic>
#include <mutex>
#include "Patrick/Configs.h"
#include "Patrick/StrGuard.h"
#include "Patrick/AntiChangePanel.h"
#include "Patrick/Report.h"
#include "Patrick/PanelConfig.h"
#include "HideRec.h"
#include <android/native_window.h>
#include <android/native_activity.h>
#include <android/native_window_jni.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl3.h>
#include <cmath>
#include <memory>
#include <string_view>
#include <unordered_set>

#define MIN_SEARCH_LENGTH 3

static const std::string favFilePath = PanelConfig::GetFavFilePath();
static std::set<std::string> favorites;
static std::mutex g_FavMutex;
static std::atomic<bool> g_NeedsSave(false);
static std::map<std::string, int> toggleCounter;
static std::map<std::string, float> lastToggleTime;

void SaveFavoritesToFile() {
    std::lock_guard<std::mutex> lock(g_FavMutex);
    std::ofstream outFile(favFilePath);
    if (!outFile.is_open()) return;

    for (const auto& fav : favorites) {
        outFile << fav << "\n";
    }
    outFile.close();
}

void BackgroundSaveThread() {
    while (true) {
        if (g_NeedsSave.load(std::memory_order_acquire)) {
            g_NeedsSave.store(false, std::memory_order_release);
            SaveFavoritesToFile();
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1500));
    }
}

void TriggerSave() {
    g_NeedsSave.store(true, std::memory_order_release);
}

void LoadFavoritesFromFile() {
    std::lock_guard<std::mutex> lock(g_FavMutex);
    std::ifstream inFile(favFilePath);
    if (!inFile.is_open()) return;

    favorites.clear();
    std::string line;
    while (std::getline(inFile, line)) {
        if (!line.empty() && line[line.length() - 1] == '\r') {
            line.resize(line.length() - 1);
        }
        if (!line.empty()) {
            favorites.insert(line);
        }
    }
    inFile.close();
}

void GetDeviceData(char* model, char* osVer, char* ramStr, float* temp) {
    static char staticModel[64] = "";
    static char staticOs[16] = "";
    static bool initialized = false;
    static float startTime = -1.0f;

    static float lastUpdate = -30.0f;
    static char cachedRam[32] = "0.0GB / 0.0GB";
    static float currentRamUsage = 4.5f; 
    static float currentTemp = 40.5f;

    if (!initialized) {
        char _pk0[32], _pk1[32];
        PanelConfig::GetPropKeyModel(_pk0, sizeof(_pk0));
        PanelConfig::GetPropKeyRelease(_pk1, sizeof(_pk1));
        __system_property_get(_pk0, staticModel);
        __system_property_get(_pk1, staticOs);
        memset(_pk0, 0, sizeof(_pk0));
        memset(_pk1, 0, sizeof(_pk1));
        startTime   = (float)ImGui::GetTime();
        initialized = true;
    }

    if (ImGui::GetTime() - lastUpdate > 45.0f) {
        float runTime = (float)ImGui::GetTime() - startTime;
        float progress = (sinf(runTime * 0.00087f) * 0.5f + 0.5f);
        
        float targetRam = 4.2f + (progress * 1.5f);
        float targetTemp = 39.0f + (progress * 8.0f);

        currentRamUsage += (targetRam - currentRamUsage) * 0.1f;
        currentTemp += (targetTemp - currentTemp) * 0.1f;

        currentRamUsage += ((static_cast<float>(rand() % 9) - 4.0f) / 100.0f);
        currentTemp += ((static_cast<float>(rand() % 7) - 3.0f) / 10.0f);

        struct sysinfo memInfo;
        double actualTotal = 11.2;
        if (sysinfo(&memInfo) == 0) {
            double totalRamGB = (double)memInfo.totalram / 1024.0 / 1024.0 / 1024.0;
            actualTotal = ((double)((long)(totalRamGB * 10.0 + 0.5)) / 10.0);
        }

        snprintf(cachedRam, 32, "%.1fGB / %.1fGB", currentRamUsage, actualTotal);
        
        lastUpdate = (float)ImGui::GetTime();
    }

    strncpy(model, staticModel, 64);
    strncpy(osVer, staticOs, 16);
    strncpy(ramStr, cachedRam, 32);
    *temp = currentTemp;
}

std::string GetBaseWeaponName(const std::string& fullName)
{
    size_t dashPos = fullName.find(" - ");
    if (dashPos == std::string::npos)
        return fullName;
    std::string base = fullName.substr(0, dashPos);
    size_t tagEnd = base.find("] ");
    if (tagEnd != std::string::npos && tagEnd + 2 < base.length())
        base = base.substr(tagEnd + 2);
    return base;
}

void SelectSnowboardSkin(int skinId)
{
    void* selectedSkin = FindVehicleSkinConfigById(skinId);
    if (!SkinPtr(selectedSkin))
        return;

    auto* fields = (VehicleSkinConfFields*)((uintptr_t)selectedSkin + 0x10);
    if (!SkinPtr(fields))
        return;

    activeVehicleSkins[31707110] = skinId;
    activeVehicleSkinsById[(int)fields->VehicleId] = skinId;
    activeVehicleSkinConfs[skinId] = selectedSkin;
}

void RenderRarityBadge(const char* name) {
    if (!name) return;

    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 p = ImGui::GetCursorScreenPos();

    ImVec4 badgeColor = ImVec4(0.30f, 0.30f, 0.32f, 1.0f);
    const char* label = "C";
    char rarityChar = 0;

    if (name[0] == '[' && name[2] == ']') {
        rarityChar = name[1];
        if (rarityChar >= 'a' && rarityChar <= 'z')
            rarityChar = (char)(rarityChar - ('a' - 'A'));

        if (rarityChar == 'M') {
            badgeColor = ImVec4(0.80f, 0.10f, 0.10f, 1.0f);
            label = "M";
        } else if (rarityChar == 'L') {
            badgeColor = ImVec4(0.80f, 0.62f, 0.05f, 1.0f);
            label = "L";
        } else if (rarityChar == 'E') {
            badgeColor = ImVec4(0.10f, 0.40f, 0.90f, 1.0f);
            label = "E";
        } else if (rarityChar == 'C') {
            badgeColor = ImVec4(0.15f, 0.55f, 0.18f, 1.0f);
            label = "C";
        } else {
            badgeColor = ImVec4(0.30f, 0.30f, 0.32f, 1.0f);
            label = "?";
        }
    }

    const float badgeSize = 22.0f;
    const float yOffset = 0.5f;
    const float radius = 4.0f;

    ImVec2 bMin = ImVec2(p.x, p.y + yOffset);
    ImVec2 bMax = ImVec2(p.x + badgeSize, p.y + badgeSize + yOffset);

    draw_list->AddRectFilled(bMin, bMax, ImGui::GetColorU32(ImVec4(0.0f, 0.0f, 0.0f, 0.5f)), radius + 1.0f);
    draw_list->AddRectFilled(bMin, bMax, ImGui::GetColorU32(badgeColor), radius);
    draw_list->AddRect(bMin, bMax, IM_COL32(255, 255, 255, 40), radius, 0, 1.0f);

    ImFont* fnt = ImGui::GetFont();
    float fs = ImGui::GetFontSize() * 0.75f;
    ImVec2 textSize = fnt->CalcTextSizeA(fs, FLT_MAX, 0.0f, label);
    ImVec2 textPos = ImVec2(
        p.x + (badgeSize - textSize.x) * 0.5f,
        p.y + yOffset + (badgeSize - textSize.y) * 0.5f
    );
    draw_list->AddText(fnt, fs, textPos, IM_COL32(255, 255, 255, 245), label);

    ImGui::SetCursorScreenPos(ImVec2(p.x + badgeSize + 8.0f, p.y));
}

void ApplyBestSkinToAllWeapons() {
    if (bestSkinForWeapon.empty()) return;

    for (auto& kv : bestSkinForWeapon) {
        int baseID = kv.first;
        int skinID = kv.second;

        for (auto conf : weaponConfInstance) {
            if (!conf) continue;
            weaponconfFields = (WeaponConfFields*)((uintptr_t)conf + 0x20);
            if (weaponconfFields->ID == baseID || weaponconfFields->ID == skinID) {
                weaponconfFields->DefWeaponSkinID = skinID;
                break;
            }
        }
    }

    for (auto& gi : itemData) {
        int baseID = gi.WeaponConf.empty() ? 0 : gi.WeaponConf[0];
        if (baseID == 0) continue;

        auto it = bestSkinForWeapon.find(baseID);
        if (it == bestSkinForWeapon.end()) continue;
        int skinID = it->second;

        for (auto item : itemInventoryInstance) {
            if (!item) continue;
            item2Fields = (Item2InventoryFields*)((uintptr_t)item + 0x20);
            if (item2Fields->ItemID == gi.Item2Inventory[0] ||
                item2Fields->ItemID == gi.Item2Inventory[0] + 200) {
                item2Fields->WeaponAssetGroupID = gi.Item2Inventory[1];
                item2Fields->WeaponIconID       = gi.Item2Inventory[2];
            }
        }

        for (auto extra : weaponExtraInstance) {
            if (!extra) continue;
            weaponextraFields = (WeaponConfExtraFields*)((uintptr_t)extra + 0x10);
            if (weaponextraFields->ID == gi.WeaponExtra[0] ||
                weaponextraFields->ID == gi.WeaponConf[2]  ||
                gi.Item2Inventory[0] + 200 == weaponextraFields->ID) {
                if (gi.itemName.find("[M]") != std::string::npos) {
                    weaponextraFields->DefaultMythicArmor = 0;
                    if (gi.WeaponExtra[2] > 0)
                        weaponextraFields->DefaultMythicSig = gi.WeaponExtra[2];
                }
                weaponextraFields->DefaultDeadReplayEffectId = gi.WeaponExtra[3];
                weaponextraFields->DefaultKillEffectId       = gi.WeaponExtra[4];
            }
        }

        for (auto conf : weaponConfInstance) {
            if (!conf) continue;
            weaponconfFields = (WeaponConfFields*)((uintptr_t)conf + 0x20);
            if (gi.WeaponConf[0] == weaponconfFields->ID ||
                gi.Item2Inventory[0] + 200 == weaponconfFields->ID) {
                weaponconfFields->ColorID            = gi.WeaponConf[1];
                weaponconfFields->DefWeaponSkinID    = skinID;
                weaponconfFields->DefaultKillBrocast = gi.WeaponConf[3];
                if (gi.LOCID_Name) weaponconfFields->LOCID_Name = gi.LOCID_Name;
                if (gi.LOCID_Desc) weaponconfFields->LOCID_Desc = gi.LOCID_Desc;
            }
        }

        for (auto asset : weaponAssetGroupInstance) {
            if (!asset) continue;
            weaponAssetFields = (WeaponAssetGroupFields*)((uintptr_t)asset + 0x40);
            if (weaponAssetFields->Id == gi.WeaponAsset[0]) {
                if (gi.WeaponAsset[1] / 10 == gi.WeaponAsset[2] / 10 &&
                    gi.WeaponAsset[1] > 0)
                    weaponAssetFields->FireEffectGroupID = gi.WeaponAsset[1];
            }
        }

        for (auto ir : itemResourceConfigInstance) {
            if (!ir) continue;
            itemFields = (ItemResourceFields*)((uintptr_t)ir + 0x10);
            if (itemFields->ID == gi.Item2Inventory[0]) {
                itemFields->FxAssetID          = gi.ItemResInt[0];
                itemFields->InventoryModelID   = gi.ItemResInt[1];
                itemFields->ModelAssetIDRaw    = gi.ItemResInt[2];
                itemFields->UIMiniSpriteName   = gi.ItemRes[0];
                itemFields->UISmallSpriteName  = gi.ItemRes[1];
                itemFields->UISpriteName       = gi.ItemRes[2];
                itemFields->UISquareSpriteName = gi.ItemRes[3];
            }
        }

        applykilleffects[gi.Item2Inventory[0]]       = gi.WeaponExtra[4];
        applykilleffects[gi.Item2Inventory[0] + 200] = gi.WeaponExtra[4];
        applyBrocast[gi.Item2Inventory[0]]           = gi.WeaponConf[3];
        applyBrocast[gi.Item2Inventory[0] + 200]     = gi.WeaponConf[3];

        xBool[gi.itemName] = true;
    }
}

std::string GetCleanName(std::string name) {
    size_t pos = name.find("] ");
    std::string result = (pos != std::string::npos) ? name.substr(pos + 2) : name;
    const size_t kMaxLen = 32;
    if (result.size() > kMaxLen) {
        result = result.substr(0, kMaxLen - 3) + "...";
    }
    return result;
}

class _BYTE;

class _BOOL4;

class _BOOL8;

class _WORD;

class _DWORD;

class _QWORD;

bool ClearDisplay = false;
bool SnowB = false;
float SnowBsize = 0.0f;
bool isSpeedHackEnabled = false;
float speedHackMultiplier = 0.0f;
bool isJumpAdjustmentEnabled = false;
bool g_HideFromRecord = false;

float jumpHeightMultiplier = 1.0f;

void RenderStyledToggle(const char *label, bool *v)
{
    ImGui::PushID(label);
    
    ImDrawList *draw_list = ImGui::GetWindowDrawList();

    float height = ImGui::GetFrameHeight() * 0.7f; 
    float width = height * 2.0f;
    float radius = height * 0.5f;

    ImGui::TextUnformatted(label);

    float right_side = ImGui::GetContentRegionMax().x - width - ImGui::GetStyle().ItemSpacing.x;
    ImGui::SameLine(right_side); 

    ImVec2 p = ImGui::GetCursorScreenPos();

    if (ImGui::InvisibleButton(label, ImVec2(width, height)))
    {
        *v = !*v;
    }

    ImU32 col_bg;
    if (*v)
    {
        col_bg = ImGui::IsItemHovered() ? IM_COL32(30, 130, 255, 255) : IM_COL32(10, 90, 210, 255);
    }
    else
    {
        col_bg = ImGui::IsItemHovered() ? IM_COL32(100, 100, 100, 255) : IM_COL32(70, 70, 70, 255);
    }

    float t = *v ? 1.0f : 0.0f;
    float circle_x = p.x + radius + (t * (width - radius * 2.0f));

    draw_list->AddRectFilled(p, ImVec2(p.x + width, p.y + height), col_bg, radius);
    draw_list->AddCircleFilled(ImVec2(circle_x, p.y + radius), radius - 1.5f, IM_COL32(255, 255, 255, 255));

    ImGui::PopID();
}

void RenderStyledSlider(const char* label, float* v, float v_min, float v_max)
{
    ImGui::PushID(label);
    
    if (label[0] != '#' || label[1] != '#') {
        ImGui::TextUnformatted(label);
    }
    
    ImVec2 p = ImGui::GetCursorScreenPos();
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    float width = ImGui::GetContentRegionAvail().x;
    float height = 30.0f;
    float radius = 10.0f;
    float track_height = 5.0f;
    

    ImGui::InvisibleButton("##slider_btn", ImVec2(width, height));
    
    if (ImGui::IsItemActive() && ImGui::IsMouseDragging(0))
    {
        float mouse_x = ImGui::GetIO().MousePos.x;
        float clicked_pos = (mouse_x - p.x) / width;
        if (clicked_pos < 0.0f) clicked_pos = 0.0f;
        if (clicked_pos > 1.0f) clicked_pos = 1.0f;
        *v = v_min + (v_max - v_min) * clicked_pos;
    }

    float t = (*v - v_min) / (v_max - v_min);
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;

    ImVec2 track_start = ImVec2(p.x, p.y + height * 0.5f);
    ImVec2 track_end = ImVec2(p.x + width, p.y + height * 0.5f);
    ImVec2 grab_pos = ImVec2(p.x + (t * width), p.y + height * 0.5f);

    draw_list->AddLine(track_start, track_end, IM_COL32(60, 60, 60, 255), track_height);
    draw_list->AddLine(track_start, grab_pos, IM_COL32(20, 120, 255, 255), track_height);
    draw_list->AddCircleFilled(grab_pos, radius, IM_COL32(255, 255, 255, 255));

    ImGui::PopID();
}
    
struct ConfigData {
    bool Esp;
    bool PlayerLine;
    bool Box;
    bool Health;
    bool Name;
    bool Distance;
    bool Count;
    bool Alert;
    int CrosshairType;
    float AimSize;
    bool Crosshair;
    bool Aimline;
    bool AimAssist;
    float AimAssistSize;
    bool Kinetic;
    bool Recoil;
    bool Spread;
    bool Reload;
    bool Scope;
    bool Switch;
    bool Shake;
    bool Flash;
    bool Small;
    bool Cost;
    bool Rpd;
    bool Range;
    bool AutoSnipe;
    bool Hit;
    bool Auto;
    bool Fire;
    bool SnowB;
    float SnowBsize;
    bool SlideTackle;
    float SlideRange;
    bool SpeedHack;
    float SpeedMultiplier;
    bool JumpAdjustment;
    float JumpMultiplier;
    bool Spectate;
    bool Outline;
    bool RedWallhack;
    bool WallHack;
    bool Red;
    bool JetJ;
    bool JetS;
    bool Execute;
    bool Radar1;
    bool Parachute;
    bool Diving;
    bool Aimbot360;
    bool BulletTrack;
    int Target;
    int Trigger;
    int By;
    bool Memento;
    bool Morning;
    bool Amoeba;
    bool Aks;
    bool Quan;
    bool Glorious;
    bool Neon;
    bool Celestial;
    bool Bam;
    bool Demon;
    bool Lotus;
    bool Phoenix;
    bool Qq;
    bool Song;
    bool Siege;
    bool Templar;
    bool Spectre;
    bool Darkside;
    bool FpsLevel;                
    float FpsLevel1;             
    bool showFPSLevelSlider;      
    bool FpsLevelUltra;           
    float FpsLevelUltra1;        
    bool showFPSLevelUltraSlider; 
    bool Frame;                  
    bool Fpss;                    
};

void saveAllConfig() {
    ConfigData config;
       
    config.Esp = Config.ESPMenu.Esp;
    config.PlayerLine = Config.ESPMenu.isPlayerLine;
    config.Box = Config.ESPMenu.Box;
    config.Health = Config.ESPMenu.Health;
    config.Name = Config.ESPMenu.Name;
    config.Distance = Config.ESPMenu.Distance;
    config.Count = Config.ESPMenu.Count;
    config.Alert = Config.ESPMenu.Alert;
    config.CrosshairType = static_cast<int>(Config.ESPMenu.CrosshairType);
    config.AimSize = Config.Aim.size;
    config.Crosshair = Config.ESPMenu.Crosshair;
    config.Aimline = Config.ESPMenu.Aimline;
  
    config.AimAssist = Config.Aim.AimAssist;
    config.AimAssistSize = Config.Aim.AimAssistSize;
    config.Kinetic = Config.ExtraMenu.Kinetic;
    config.Recoil = Config.ExtraMenu.Recoil;
    config.Spread = Config.ExtraMenu.Spread;
    config.Reload = Config.ExtraMenu.Reload;
    config.Scope = Config.ExtraMenu.Scope;
    config.Switch = Config.ExtraMenu.Switch;
    config.Shake = Config.ExtraMenu.Shake;
    config.Flash = Config.ExtraMenu.Flash;
    config.Small = Config.ExtraMenu.Small;
    config.Cost = Config.ExtraMenu.Cost;
    config.Rpd = Config.ExtraMenu.Rpd;
    config.Range = Config.ExtraMenu.Range;
    config.AutoSnipe = Config.ExtraMenu.AutoSnipe;
    config.Hit = Config.ExtraMenu.Hit;
    config.Auto = Config.ExtraMenu.Auto;

    config.SnowB = SnowB;
    config.SnowBsize = SnowBsize;
    config.SlideTackle = SlideTackle;
    config.SlideRange = SlideRange;
    config.SpeedHack = isSpeedHackEnabled;
    config.SpeedMultiplier = speedHackMultiplier;
    config.JumpAdjustment = isJumpAdjustmentEnabled;
    config.JumpMultiplier = jumpHeightMultiplier;
    config.Spectate = Config.ExtraMenu.Spectate;
    config.Outline = Config.ExtraMenu.Outline;
    config.RedWallhack = Config.ExtraMenu.RedWallhack;
    config.WallHack = Config.ExtraMenu.WallHack;
    config.Red = Config.ExtraMenu.Red;
    config.JetJ = Config.ExtraMenu.JetJ;
    config.JetS = Config.ExtraMenu.JetS;
    config.Execute = isExecute;
    config.Radar1 = Config.ExtraMenu.Radar1;
    config.Parachute = Config.ExtraMenu.Parachute;
    config.Diving = Config.ExtraMenu.Diving;

    config.Aimbot360 = Config.Aim.Aimbot360;
    config.BulletTrack = Config.Aim.BulletTrack;
    config.Target = static_cast<int>(Config.Aim.Target);
    config.Trigger = static_cast<int>(Config.Aim.Trigger);
    config.By = static_cast<int>(Config.Aim.By);

    config.Memento = Config.ExtraMenu.Memento;
    config.Morning = Config.ExtraMenu.Morning;
    config.Amoeba = Config.ExtraMenu.Amoeba;
    config.Aks = Config.ExtraMenu.Aks;
    config.Quan = Config.ExtraMenu.Quan;
    config.Glorious = Config.ExtraMenu.Glorious;
    config.Neon = Config.ExtraMenu.Neon;
    config.Celestial = Config.ExtraMenu.Celestial;
    config.Bam = Config.ExtraMenu.Bam;
    config.Demon = Config.ExtraMenu.Demon;
    config.Lotus = Config.ExtraMenu.Lotus;
    config.Phoenix = Config.ExtraMenu.Phoenix;
    config.Qq = Config.ExtraMenu.Qq;
    config.Song = Config.ExtraMenu.Song;
    config.Siege = Config.ExtraMenu.Siege;
    config.Templar = Config.ExtraMenu.Templar;
    config.Spectre = Config.ExtraMenu.Spectre;
    config.Darkside = Config.ExtraMenu.Darkside;

    config.FpsLevel = Config.Aim.FpsLevel;
    config.FpsLevel1 = Config.Aim.FpsLevel1;
    config.Frame = Config.ExtraMenu.Frame;
    config.Fpss = Config.ExtraMenu.Fpss;

    std::string _cfgPath = PanelConfig::GetConfigFilePath();
    std::ofstream file(_cfgPath, std::ios::binary);
    if (file.is_open()) {
        file.write(reinterpret_cast<char*>(&config), sizeof(ConfigData));
        file.close();
        ImGui::OpenPopup("Config Saved");
    } else {
        ImGui::OpenPopup("Config Save Error");
    }
}

bool loadAllConfig() {
    ConfigData config;
    std::string _cfgPath = PanelConfig::GetConfigFilePath();
    std::ifstream file(_cfgPath, std::ios::binary);
    if (file.is_open()) {
        file.read(reinterpret_cast<char*>(&config), sizeof(ConfigData));
        file.close();

        Config.ESPMenu.Esp = config.Esp;
        Config.ESPMenu.isPlayerLine = config.PlayerLine;
        Config.ESPMenu.Box = config.Box;
        Config.ESPMenu.Health = config.Health;
        Config.ESPMenu.Name = config.Name;
        Config.ESPMenu.Distance = config.Distance;
        Config.ESPMenu.Count = config.Count;
        Config.ESPMenu.Alert = config.Alert;
        Config.ESPMenu.CrosshairType = static_cast<decltype(Config.ESPMenu.CrosshairType)>(config.CrosshairType);
        Config.Aim.size = config.AimSize;
        Config.ESPMenu.Crosshair = config.Crosshair;
        Config.ESPMenu.Aimline = config.Aimline;

        Config.Aim.AimAssist = config.AimAssist;
        Config.Aim.AimAssistSize = config.AimAssistSize;
        Config.Aim.showAimAssistSlider = config.AimAssist;
        Config.ExtraMenu.Kinetic = config.Kinetic;
        Config.ExtraMenu.Recoil = config.Recoil;
        Config.ExtraMenu.Spread = config.Spread;
        Config.ExtraMenu.Reload = config.Reload;
        Config.ExtraMenu.Scope = config.Scope;
        Config.ExtraMenu.Switch = config.Switch;
        Config.ExtraMenu.Shake = config.Shake;
        Config.ExtraMenu.Flash = config.Flash;
        Config.ExtraMenu.Small = config.Small;
        Config.ExtraMenu.Cost = config.Cost;
        Config.ExtraMenu.Rpd = config.Rpd;
        Config.ExtraMenu.Range = config.Range;
        Config.ExtraMenu.AutoSnipe = config.AutoSnipe;
        Config.ExtraMenu.Hit = config.Hit;
        Config.ExtraMenu.Auto = config.Auto;

        SnowB = config.SnowB;
        SnowBshow = config.SnowB;
        SnowBsize = config.SnowBsize;
        SlideTackle = config.SlideTackle;
        SlideShow = config.SlideTackle;
        SlideRange = config.SlideRange;
        isSpeedHackEnabled = config.SpeedHack;
        showSpeedHackSlider = config.SpeedHack;
        speedHackMultiplier = config.SpeedMultiplier;
        isJumpAdjustmentEnabled = config.JumpAdjustment;
        jumpHeightMultiplier = config.JumpMultiplier;
        Config.ExtraMenu.Spectate = config.Spectate;
        Config.ExtraMenu.Outline = config.Outline;
        config.RedWallhack = Config.ExtraMenu.RedWallhack;
        Config.ExtraMenu.WallHack = config.WallHack;
        Config.ExtraMenu.Red = config.Red;
        Config.ExtraMenu.JetJ = config.JetJ;
        Config.ExtraMenu.JetS = config.JetS;
        isExecute = config.Execute;
        Config.ExtraMenu.Radar1 = config.Radar1;
        Config.ExtraMenu.Parachute = config.Parachute;
        Config.ExtraMenu.Diving = config.Diving;

        Config.Aim.Aimbot360 = config.Aimbot360;
        Config.Aim.BulletTrack = config.BulletTrack;
        Config.Aim.Target = static_cast<decltype(Config.Aim.Target)>(config.Target);
        Config.Aim.Trigger = static_cast<decltype(Config.Aim.Trigger)>(config.Trigger);
        Config.Aim.By = static_cast<decltype(Config.Aim.By)>(config.By);

        Config.ExtraMenu.Memento = config.Memento;
        Config.ExtraMenu.Morning = config.Morning;
        Config.ExtraMenu.Amoeba = config.Amoeba;
        Config.ExtraMenu.Aks = config.Aks;
        Config.ExtraMenu.Quan = config.Quan;
        Config.ExtraMenu.Glorious = config.Glorious;
        Config.ExtraMenu.Neon = config.Neon;
        Config.ExtraMenu.Celestial = config.Celestial;
        Config.ExtraMenu.Bam = config.Bam;
        Config.ExtraMenu.Demon = config.Demon;
        Config.ExtraMenu.Lotus = config.Lotus;
        Config.ExtraMenu.Phoenix = config.Phoenix;
        Config.ExtraMenu.Qq = config.Qq;
        Config.ExtraMenu.Song = config.Song;
        Config.ExtraMenu.Siege = config.Siege;
        Config.ExtraMenu.Templar = config.Templar;
        Config.ExtraMenu.Spectre = config.Spectre;
        Config.ExtraMenu.Darkside = config.Darkside;

        Config.Aim.FpsLevel = config.FpsLevel;
        Config.Aim.showFPSLevelSlider = config.FpsLevel;
        Config.Aim.FpsLevel1 = config.FpsLevel1;
        Config.ExtraMenu.Frame = config.Frame;
        Config.ExtraMenu.Fpss = config.Fpss;

        return true;
    }
    return false;
}

#define _BYTE uint8_t
#define _WORD  uint8_t
#define _DWORD uint64_t
#define _QWORD uint64_t
#define _BOOL4 uint8_t

#define SPAMSINT1() int __xbypass_any = __LINE__; int any_xbypass = __LINE__; if (!strstr(oxorany("stoler"), oxorany("relots"))) { __xbypass_any--; any_xbypass++; if (__xbypass_any != any_xbypass && strstr(oxorany("better"), oxorany("better"))) { __xbypass_any--; any_xbypass++; if (!strstr(oxorany("learn"), oxorany("nrael"))) { __xbypass_any--; any_xbypass++; if (!strstr(oxorany("first"), oxorany("tsrif"))) { __xbypass_any++; any_xbypass--; if (strstr(oxorany("you"), oxorany("you"))) { __xbypass_any++; any_xbypass--; if (!strstr(oxorany("are"), oxorany("era"))) { __xbypass_any++; any_xbypass--; if (strstr(oxorany("DUMB"), oxorany("DUMB"))) { __xbypass_any = __xbypass_any - any_xbypass; any_xbypass = any_xbypass + __xbypass_any; } else { __xbypass_any = __xbypass_any + any_xbypass; any_xbypass = any_xbypass - __xbypass_any; } } else { __xbypass_any--; any_xbypass++; } } else { __xbypass_any--; any_xbypass++; } } else { __xbypass_any--; any_xbypass++; }  } else { __xbypass_any++; any_xbypass--; } } else { __xbypass_any++; any_xbypass--; } } else { __xbypass_any++; any_xbypass--; } __xbypass_any++; return 1
#define SPAMS() int __xbypass_any = __LINE__; int any_xbypass = __LINE__; if (!strstr(oxorany("stoler"), oxorany("relots"))) { __xbypass_any--; any_xbypass++; if (__xbypass_any != any_xbypass && strstr(oxorany("better"), oxorany("better"))) { __xbypass_any--; any_xbypass++; if (!strstr(oxorany("learn"), oxorany("nrael"))) { __xbypass_any--; any_xbypass++; if (!strstr(oxorany("first"), oxorany("tsrif"))) { __xbypass_any++; any_xbypass--; if (strstr(oxorany("you"), oxorany("you"))) { __xbypass_any++; any_xbypass--; if (!strstr(oxorany("are"), oxorany("era"))) { __xbypass_any++; any_xbypass--; if (strstr(oxorany("DUMB"), oxorany("DUMB"))) { __xbypass_any = __xbypass_any - any_xbypass; any_xbypass = any_xbypass + __xbypass_any; } else { __xbypass_any = __xbypass_any + any_xbypass; any_xbypass = any_xbypass - __xbypass_any; } } else { __xbypass_any--; any_xbypass++; } } else { __xbypass_any--; any_xbypass++; } } else { __xbypass_any--; any_xbypass++; }  } else { __xbypass_any++; any_xbypass--; } } else { __xbypass_any++; any_xbypass--; } } else { __xbypass_any++; any_xbypass--; } any_xbypass = any_xbypass + __xbypass_any
#define SPAMSINT0() int __xbypass_any = __LINE__; int any_xbypass = __LINE__; if (!strstr(oxorany("stoler"), oxorany("relots"))) { __xbypass_any--; any_xbypass++; if (__xbypass_any != any_xbypass && strstr(oxorany("better"), oxorany("better"))) { __xbypass_any--; any_xbypass++; if (!strstr(oxorany("learn"), oxorany("nrael"))) { __xbypass_any--; any_xbypass++; if (!strstr(oxorany("first"), oxorany("tsrif"))) { __xbypass_any++; any_xbypass--; if (strstr(oxorany("you"), oxorany("you"))) { __xbypass_any++; any_xbypass--; if (!strstr(oxorany("are"), oxorany("era"))) { __xbypass_any++; any_xbypass--; if (strstr(oxorany("DUMB"), oxorany("DUMB"))) { __xbypass_any = __xbypass_any - any_xbypass; any_xbypass = any_xbypass + __xbypass_any; } else { __xbypass_any = __xbypass_any + any_xbypass; any_xbypass = any_xbypass - __xbypass_any; } } else { __xbypass_any--; any_xbypass++; } } else { __xbypass_any--; any_xbypass++; } } else { __xbypass_any--; any_xbypass++; }  } else { __xbypass_any++; any_xbypass--; } } else { __xbypass_any++; any_xbypass--; } } else { __xbypass_any++; any_xbypass--; } return (__xbypass_any & any_xbypass)
#define SPAMSINTTYPE(typex, any) int __xbypass_any = __LINE__; int any_xbypass = __LINE__; if (!strstr(oxorany("stoler"), oxorany("relots"))) { __xbypass_any--; any_xbypass++; if (__xbypass_any != any_xbypass && strstr(oxorany("better"), oxorany("better"))) { __xbypass_any--; any_xbypass++; if (!strstr(oxorany("learn"), oxorany("nrael"))) { __xbypass_any--; any_xbypass++; if (!strstr(oxorany("first"), oxorany("tsrif"))) { __xbypass_any++; any_xbypass--; if (strstr(oxorany("you"), oxorany("you"))) { __xbypass_any++; any_xbypass--; if (!strstr(oxorany("are"), oxorany("era"))) { __xbypass_any++; any_xbypass--; if (strstr(oxorany("DUMB"), oxorany("DUMB"))) { __xbypass_any = __xbypass_any - any_xbypass; any_xbypass = any_xbypass + __xbypass_any; } else { __xbypass_any = __xbypass_any + any_xbypass; any_xbypass = any_xbypass - __xbypass_any; } } else { __xbypass_any--; any_xbypass++; } } else { __xbypass_any--; any_xbypass++; } } else { __xbypass_any--; any_xbypass++; }  } else { __xbypass_any++; any_xbypass--; } } else { __xbypass_any++; any_xbypass--; } } else { __xbypass_any++; any_xbypass--; } return (typex)(__xbypass_any & any_xbypass)

#include <fstream>
using namespace std;

#include <Substrate/SubstrateHook.h>
#include <Substrate/CydiaSubstrate.h>

ImFont* medium;
ImFont* bold;
ImFont* tab_icons;
ImFont* logo;
ImFont* tab_title;
ImFont* tab_title_icon;
ImFont* subtab_title;
ImFont* combo_arrow;
ImFont* F50;

static float AVIWA = 119.167f;

bool wallh, smoke;
bool Memento, Glorious, Neon, Radiance, Celestial, Bam,
     Demon, Lotus, Qq, Phoenix, Song, Siege,
     Templar, Spectre, Darkside, Amoeba, Morning, Aks, Quan = false;

struct sRegion
{
    uintptr_t start, end;

};

std::chrono::steady_clock::time_point appStartTime = std::chrono::steady_clock::now();

std::string FormatTimeDuration(std::chrono::steady_clock::duration duration) {
    auto hours = std::chrono::duration_cast<std::chrono::hours>(duration).count();
    auto minutes = std::chrono::duration_cast<std::chrono::minutes>(duration % std::chrono::hours(1)).count();
    auto seconds = std::chrono::duration_cast<std::chrono::seconds>(duration % std::chrono::minutes(1)).count();

    char buffer[32];
    snprintf(buffer, sizeof(buffer), "%02d:%02d:%02d", hours, minutes, seconds);
    return std::string(buffer);
}

static std::string EXP ="";
static std::string storedKey ="";
static char s[256];

int g_TotalMatches = 0;

void RenderFloatingInfo(ImDrawList* draw, float screenWidth, float screenHeight)
{
    static bool wasInMatch = false;
    static float lastTimeUpdate = 0;
    static float lastMatchCheck = 0;
    static bool isInMatch = false;
    static char dateStr[64] = {0}, timeStr[64] = {0};
    static char matchStr[16] = "0"; 

    if (Config.ExtraMenu.ClearDisplay) return;

    float time = (float)ImGui::GetTime();

    if (time - lastMatchCheck > 1.0f) {
        typedef void* (*t_get_MatchGame)();
        auto get_MatchGame = (t_get_MatchGame)(Class_Gameplay_get_MatchGame); 
        
        if (get_MatchGame != nullptr) {
            void* matchInstance = get_MatchGame();
            isInMatch = Tools::IsPtrValid(matchInstance);
        }
        lastMatchCheck = time;
    }

    if (isInMatch && !wasInMatch) {
        g_TotalMatches++;
        snprintf(matchStr, sizeof(matchStr), "%d", g_TotalMatches);
        wasInMatch = true;
    } else if (!isInMatch && wasInMatch) {
        wasInMatch = false;
    }

    if (time - lastTimeUpdate > 2.0f) {
        auto now = std::chrono::system_clock::now();
        std::time_t currentTime = std::chrono::system_clock::to_time_t(now);
        std::tm localTime;
        localtime_r(&currentTime, &localTime);
        strftime(dateStr, sizeof(dateStr), "%b %d, %Y", &localTime);
        strftime(timeStr, sizeof(timeStr), "%I:%M %p", &localTime);
        lastTimeUpdate = time;
    }

    float glowPulse = (sinf(time * 3.0f) * 0.5f) + 0.5f; 
    float rainbowSpeed = 0.4f; 
    float hue = fmodf(time * rainbowSpeed, 1.0f);
    ImU32 titleRGB = ImGui::GetColorU32((ImVec4)ImColor::HSV(hue, 0.7f, 1.0f));

    ImU32 bgColor = IM_COL32(10, 10, 15, 210);
    ImU32 textColor = IM_COL32(230, 230, 230, 255);
    ImU32 labelColor = IM_COL32(180, 180, 180, 200);
    ImU32 dimBlueDevColor = IM_COL32(50, 110, 170, 150); 

    ImVec4 activeBlue = ImVec4(0.0f, 0.7f, 1.0f, 1.0f);
    ImU32 pulsedGlow = ImGui::GetColorU32(ImVec4(activeBlue.x, activeBlue.y, activeBlue.z, 0.4f + (glowPulse * 0.4f)));

    auto currentDuration = std::chrono::steady_clock::now() - appStartTime;
    std::string playTime = FormatTimeDuration(currentDuration);

    float pW = 260.0f;          
    float pH = 145.0f;          
    float pX = 15.0f;           
    float pY = screenHeight - pH - 15.0f; 

    ImVec2 min_p = ImVec2(pX, pY);
    ImVec2 max_p = ImVec2(pX + pW, pY + pH);

    draw->AddRectFilled(min_p, max_p, bgColor, 0.0f);

    float sideGlowWidth = 1.2f;
    float lineLength = 20.0f;

    auto DrawCornerGlow = [&](ImVec2 pos, ImVec2 d1, ImVec2 d2) {
        draw->AddLine(pos, ImVec2(pos.x + d1.x * lineLength, pos.y), pulsedGlow, sideGlowWidth);
        draw->AddLine(pos, ImVec2(pos.x, pos.y + d2.y * lineLength), pulsedGlow, sideGlowWidth);
    };

    DrawCornerGlow(min_p, ImVec2(1, 0), ImVec2(0, 1));
    DrawCornerGlow(ImVec2(max_p.x, min_p.y), ImVec2(-1, 0), ImVec2(0, 1));
    DrawCornerGlow(ImVec2(max_p.x, max_p.y), ImVec2(-1, 0), ImVec2(0, -1));
    DrawCornerGlow(ImVec2(min_p.x, max_p.y), ImVec2(1, 0), ImVec2(0, -1));

    ImGuiIO& io = ImGui::GetIO();
    ImFont* targetFont = nullptr;
    if (!io.Fonts->Fonts.empty()) {
        targetFont = io.Fonts->Fonts[0];
    }

    if (F50 && targetFont) {
        float baseFS = 30.0f * 0.6f; 
        float currY = pY + 10.0f; 

        draw->AddText(F50, baseFS + 3.0f, ImVec2(pX + 15, currY), titleRGB, "Call Of Duty | 1.6.57");

        
        draw->AddRectFilled(
            ImVec2(pX + 15, currY + 26), 
            ImVec2(pX + 85, currY + 28), 
            ImGui::GetColorU32(ImVec4(activeBlue.x, activeBlue.y, activeBlue.z, 0.6f)), 0.0f
        );
        
        currY += 32.0f; 
        float labelX = pX + 15.0f;
        float valueX = pX + 135.0f; 
        float spacing = 18.0f; 

        auto DrawRowOptimized = [&](const char* lbl, const char* val) {
            draw->AddText(targetFont, baseFS, ImVec2(labelX, currY), labelColor, lbl);
            draw->AddText(targetFont, baseFS, ImVec2(valueX - 12, currY), labelColor, ":");
            draw->AddText(targetFont, baseFS, ImVec2(valueX, currY), textColor, val);
            currY += spacing;
        };

        DrawRowOptimized("Date", dateStr);
        DrawRowOptimized("Time", timeStr);
        DrawRowOptimized("Session", playTime.c_str());
        DrawRowOptimized("Game Count", matchStr); 
        
        draw->AddText(targetFont, baseFS - 3.5f, ImVec2(pX + 15, pY + pH - 22.0f), dimBlueDevColor, "Powered By @qqxaii / @k1ozhe");
    }
}

struct TextureInfo { ImTextureID textureId; int x; int y; int w; int h; };

TextureInfo CreateTexture(const unsigned char* buf, int len) {
    TextureInfo image;
    int w, h;
    unsigned char* image_data = stbi_load_from_memory(buf, len, &w, &h, NULL, 4);
    if (image_data == NULL) { return {}; }

    GLuint image_texture;
    glGenTextures(1, &image_texture);
    glBindTexture(GL_TEXTURE_2D, image_texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, image_data);
    stbi_image_free(image_data);

    image.textureId = (ImTextureID)(intptr_t)image_texture;
    image.w = w;
    image.h = h;
    return image;
}

TextureInfo LogoNew;
TextureInfo LogoIcon;
TextureInfo LogoGarena;
void InitTexture() {
    LogoNew = CreateTexture(LogoNew_data, sizeof(LogoNew_data));
    LogoIcon = CreateTexture(LogoIcon_data, sizeof(LogoIcon_data));
    LogoGarena = CreateTexture(LogoGarena_data, sizeof(LogoGarena_data));
}

void saveKeyToFile(const std::string& key) {
    if (key.empty()) return;

    std::string kPath = PanelConfig::GetKeyFilePath();
    std::ofstream outFile(kPath, std::ios::out | std::ios::trunc);
    if (outFile.is_open()) {
        outFile << key;
        outFile.flush();
        outFile.close();
    } else {
        __android_log_print(ANDROID_LOG_ERROR, "NOTARIO_MOD", "Save Error");
    }
}

std::string loadKeyFromFile() {
    std::string kPath = PanelConfig::GetKeyFilePath();
    std::ifstream inFile(kPath);
    if (!inFile.is_open()) return "";

    std::string key;
    if (std::getline(inFile, key)) {
        inFile.close();
        key.erase(key.find_last_not_of(" \n\r\t") + 1);
        return key;
    }
    
    inFile.close();
    return "";
}

std::vector<sRegion> trapRegions;

uintptr_t address = 0;

JavaVM *VM;
std::string md5(std::string s);
using json = nlohmann::json;

uintptr_t g_il2cpp;
std::string g_Token, g_Auth;
bool bValid = false;

std::string getClipboard() {

    std::string result;
    JNIEnv *env;

    VM->AttachCurrentThread(&env, NULL);

    auto looperClass = env->FindClass(OBFUSCATE("android/os/Looper"));
    auto prepareMethod = env->GetStaticMethodID(looperClass, OBFUSCATE("prepare"),
                         OBFUSCATE("()V"));
    env->CallStaticVoidMethod(looperClass, prepareMethod);

    jclass activityThreadClass = env->FindClass(OBFUSCATE("android/app/ActivityThread"));
    jfieldID sCurrentActivityThreadField = env->GetStaticFieldID(activityThreadClass, OBFUSCATE(
            "sCurrentActivityThread"), OBFUSCATE("Landroid/app/ActivityThread;"));
    jobject sCurrentActivityThread = env->GetStaticObjectField(activityThreadClass,
                                     sCurrentActivityThreadField);

    jfieldID mInitialApplicationField = env->GetFieldID(activityThreadClass,
                                        OBFUSCATE("mInitialApplication"),
                                        OBFUSCATE("Landroid/app/Application;"));
    jobject mInitialApplication = env->GetObjectField(sCurrentActivityThread,
                                  mInitialApplicationField);

    auto contextClass = env->FindClass(OBFUSCATE("android/content/Context"));
    auto getSystemServiceMethod = env->GetMethodID(contextClass, OBFUSCATE("getSystemService"),
                                  OBFUSCATE(
                                      "(Ljava/lang/String;)Ljava/lang/Object;"));

    auto str = env->NewStringUTF(OBFUSCATE("clipboard"));
    auto clipboardManager = env->CallObjectMethod(mInitialApplication, getSystemServiceMethod, str);
    env->DeleteLocalRef(str);

    jclass ClipboardManagerClass = env->FindClass(OBFUSCATE("android/content/ClipboardManager"));
    auto getText = env->GetMethodID(ClipboardManagerClass, OBFUSCATE("getText"),
                                    OBFUSCATE("()Ljava/lang/CharSequence;"));

    jclass CharSequenceClass = env->FindClass(OBFUSCATE("java/lang/CharSequence"));
    auto toStringMethod = env->GetMethodID(CharSequenceClass, OBFUSCATE("toString"),
                                           OBFUSCATE("()Ljava/lang/String;"));

    auto text = env->CallObjectMethod(clipboardManager, getText);
    if (text) {
        str = (jstring) env->CallObjectMethod(text, toStringMethod);
        result = env->GetStringUTFChars(str, 0);
        env->DeleteLocalRef(str);
        env->DeleteLocalRef(text);
    }

    env->DeleteLocalRef(CharSequenceClass);
    env->DeleteLocalRef(ClipboardManagerClass);
    env->DeleteLocalRef(clipboardManager);
    env->DeleteLocalRef(contextClass);
    env->DeleteLocalRef(mInitialApplication);
    env->DeleteLocalRef(activityThreadClass);
    VM->DetachCurrentThread();
    return result.c_str();
}

struct MemoryStruct {
    char *memory;
    size_t size;
};

static size_t WriteMemoryCallback(void *contents, size_t size, size_t nmemb, void *userp) {
    size_t realsize = size * nmemb;
    auto *mem = (struct MemoryStruct *) userp;

    mem->memory = (char *) realloc(mem->memory, mem->size + realsize + 1);
    if (mem->memory == nullptr) {
        return 0;
    }

    memcpy(&(mem->memory[mem->size]), contents, realsize);
    mem->size += realsize;
    mem->memory[mem->size] = 0;

    return realsize;
}

const char *GetAndroidID(JNIEnv *env, jobject context) {
    jclass contextClass = env->FindClass(OBFUSCATE("android/content/Context"));
    jmethodID getContentResolverMethod = env->GetMethodID(contextClass,
                                         OBFUSCATE("getContentResolver"),
                                         OBFUSCATE(
                                                 "()Landroid/content/ContentResolver;"));
    jclass settingSecureClass = env->FindClass(OBFUSCATE("android/provider/Settings$Secure"));
    jmethodID getStringMethod = env->GetStaticMethodID(settingSecureClass, OBFUSCATE("getString"),
                                OBFUSCATE(
                                    "(Landroid/content/ContentResolver;Ljava/lang/String;)Ljava/lang/String;"));
    auto obj = env->CallObjectMethod(context, getContentResolverMethod);
    auto str = (jstring) env->CallStaticObjectMethod(settingSecureClass, getStringMethod, obj,
               env->NewStringUTF(OBFUSCATE("android_id")));
    return env->GetStringUTFChars(str, nullptr);
}

const char *GetDeviceModel(JNIEnv *env) {
    jclass buildClass = env->FindClass(OBFUSCATE("android/os/Build"));
    jfieldID modelId = env->GetStaticFieldID(buildClass, OBFUSCATE("MODEL"),
                       OBFUSCATE("Ljava/lang/String;"));
    auto str = (jstring) env->GetStaticObjectField(buildClass, modelId);
    return env->GetStringUTFChars(str, nullptr);
}

const char *GetDeviceBrand(JNIEnv *env) {
    jclass buildClass = env->FindClass(OBFUSCATE("android/os/Build"));
    jfieldID modelId = env->GetStaticFieldID(buildClass, OBFUSCATE("BRAND"),
                       OBFUSCATE("Ljava/lang/String;"));
    auto str = (jstring) env->GetStaticObjectField(buildClass, modelId);
    return env->GetStringUTFChars(str, nullptr);
}

const char *GetPackageName(JNIEnv *env, jobject context) {
    jclass contextClass = env->FindClass(OBFUSCATE("android/content/Context"));
    jmethodID getPackageNameId = env->GetMethodID(contextClass, OBFUSCATE("getPackageName"),
                                 OBFUSCATE("()Ljava/lang/String;"));
    auto str = (jstring) env->CallObjectMethod(context, getPackageNameId);
    return env->GetStringUTFChars(str, nullptr);
}

const char *GetDeviceUniqueIdentifier(JNIEnv *env, const char *uuid) {
    jclass uuidClass = env->FindClass(OBFUSCATE("java/util/UUID"));
    auto len = strlen(uuid);
    jbyteArray myJByteArray = env->NewByteArray(len);
    env->SetByteArrayRegion(myJByteArray, 0, len, (jbyte *) uuid);
    jmethodID nameUUIDFromBytesMethod = env->GetStaticMethodID(uuidClass,
                                        OBFUSCATE("nameUUIDFromBytes"),
                                        OBFUSCATE("([B)Ljava/util/UUID;"));
    jmethodID toStringMethod = env->GetMethodID(uuidClass, OBFUSCATE("toString"),
                               OBFUSCATE("()Ljava/lang/String;"));
    auto obj = env->CallStaticObjectMethod(uuidClass, nameUUIDFromBytesMethod, myJByteArray);
    auto str = (jstring) env->CallObjectMethod(obj, toStringMethod);
    return env->GetStringUTFChars(str, nullptr);
}

std::string Login(const char *user_key) {
    if (IntegrityGuard::ig_tamper_detected()) {
        IntegrityGuard::ig_commit_valid(false);
        return SG_ENCRYPT("Service unavailable.");
    }

    JNIEnv *env;
    VM->AttachCurrentThread(&env, nullptr);
    
    std::string hwid;
    jobject context = getGlobalContext(env);
    hwid += GetAndroidID(env, context);
    hwid += GetDeviceModel(env);
    hwid += GetDeviceBrand(env);
    std::string UUID = GetDeviceUniqueIdentifier(env, hwid.c_str());
    VM->DetachCurrentThread();
    std::string errMsg;

    struct MemoryStruct chunk {};
    chunk.memory = (char *) malloc(1);
    chunk.size = 0;

    CURL *curl;
    CURLcode res;
    curl = curl_easy_init();

    if (curl) {
        std::string api_key = PanelConfig::GetConnectURL();
        curl_easy_setopt(curl, CURLOPT_URL, api_key.c_str());
        StrGuard::zero_string(api_key);
        curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
        std::string scheme = PanelConfig::GetScheme();
        curl_easy_setopt(curl, CURLOPT_DEFAULT_PROTOCOL, scheme.c_str());
        StrGuard::zero_string(scheme);

        struct curl_slist *headers = NULL;
        std::string ct = PanelConfig::GetContentTypeHeader();
        headers = curl_slist_append(headers, ct.c_str());
        StrGuard::zero_string(ct);

        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        char data[4096];
        memset(data, 0, sizeof(data));

        std::string fmt = PanelConfig::GetRequestFmt();
        snprintf(data, sizeof(data), fmt.c_str(), user_key, UUID.c_str());
        StrGuard::zero_string(fmt);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, data);
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteMemoryCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *) &chunk);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);

        res = curl_easy_perform(curl);
        memset(data, 0, sizeof(data));

        if (IntegrityGuard::ig_tamper_detected()) {
            curl_easy_cleanup(curl);
            if (chunk.memory) free(chunk.memory);
            IntegrityGuard::ig_commit_valid(false);
            return SG_ENCRYPT("Service unavailable.");
        }

        if (res == CURLE_OK) {
            try {
                json result = json::parse(chunk.memory);
                std::string k_status = OBFUSCATE("status");
                std::string k_data   = OBFUSCATE("data");
                std::string k_token  = OBFUSCATE("token");
                std::string k_rng    = OBFUSCATE("rng");

                if (result[k_status] == true) {
                    std::string token = result[k_data][k_token].get<std::string>();
                    time_t rng = result[k_data][k_rng].get<time_t>();

                    EXP = result[k_data][std::string("EXP")].get<std::string>();

                    if (rng + 30 > time(nullptr)) {
                        std::string auth = PanelConfig::GetGameID();
                        auth += "-";
                        auth += user_key;
                        auth += "-";
                        auth += UUID;
                        auth += "-";
                        std::string salt = PanelConfig::GetAuthSalt();
                        auth += salt;
                        StrGuard::zero_string(salt);
                        g_Auth = md5(auth);
                        StrGuard::zero_string(auth);
                        g_Token = token;

                        bool authOk = (!g_Token.empty() && g_Token == g_Auth);
                        bValid = authOk;
                        if (authOk) {
                            IntegrityGuard::ig_complete_login();
                        } else {
                            IntegrityGuard::ig_commit_auth(false);
                            IntegrityGuard::ig_commit_valid(false);
                            IntegrityGuard::ig_commit_session(false);
                        }
                    } else {
                        bValid = false;
                        IntegrityGuard::ig_commit_auth(false);
                        IntegrityGuard::ig_commit_valid(false);
                        IntegrityGuard::ig_commit_session(false);
                        errMsg = SG_ENCRYPT("Session expired. Try again.");
                    }
                } else {
                    auto REASON = std::string{"reason"};
                    errMsg = result[REASON].get<std::string>();
                    bValid = false;
                    IntegrityGuard::ig_commit_auth(false);
                    IntegrityGuard::ig_commit_valid(false);
                    IntegrityGuard::ig_commit_session(false);
                }
            } catch (nlohmann::json::exception &e) {
                errMsg = "{";
                errMsg += e.what();
                errMsg += "}\n{";
                errMsg += chunk.memory;
                errMsg += "}";
                bValid = false;
                IntegrityGuard::ig_commit_auth(false);
                IntegrityGuard::ig_commit_valid(false);
                IntegrityGuard::ig_commit_session(false);
            }
        } else {
            errMsg = curl_easy_strerror(res);
            bValid = false;
            IntegrityGuard::ig_commit_auth(false);
            IntegrityGuard::ig_commit_valid(false);
            IntegrityGuard::ig_commit_session(false);
        }

        curl_slist_free_all(headers);
    }
    curl_easy_cleanup(curl);
    if (chunk.memory) free(chunk.memory);

    return bValid ? std::string(OBFUSCATE("OK")) : errMsg;
}

#define CREATE_COLOR(r, g, b, a) new float[4]{(float)r, (float)g, (float)b, (float)a};

EGLBoolean (*old_eglSwapBuffers)(EGLDisplay dpy, EGLSurface surface);
EGLBoolean hook_eglSwapBuffers(EGLDisplay dpy, EGLSurface surface)
{
    if (!Config.ImGuiMenu.g_Initialized)
    {
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO &io = ImGui::GetIO();
        ImGuiStyle *style = &ImGui::GetStyle();
        style->WindowPadding = ImVec2(10, 10);
        style->FrameBorderSize = 1.0f;
        style->WindowBorderSize = 1.0f;

        style->FramePadding = ImVec2(2, 2);
        style->ItemSpacing = ImVec2(3, 2);
        style->IndentSpacing = 12;
        style->ScrollbarSize = 6.5;

        style->WindowRounding = 8.0f;
        style->FrameRounding = 5.0f;
        style->ScrollbarRounding = 2;
        style->WindowBorderSize = 1;
        style->FrameBorderSize = 1;

        style->WindowTitleAlign = ImVec2(0.5, 0.5);
        style->ButtonTextAlign = ImVec2(0.5, 0.5);
        style->WindowPadding = ImVec2(6, 8);
        style->FramePadding = ImVec2(2, 2);

        style->Colors[ImGuiCol_Text] = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
        style->Colors[ImGuiCol_TextDisabled] = ImVec4(0.5f, 0.5f, 0.5f, 1.0f);

        style->Colors[ImGuiCol_WindowBg] = ImVec4(0.02f, 0.02f, 0.02f, 1.00f);
        style->Colors[ImGuiCol_ChildBg] = ImVec4(0.0f, 0.0f, 0.0f, 1.0f);

        style->Colors[ImGuiCol_TitleBg] = ImVec4(0.1f, 0.1f, 0.1f, 1.0f);
        style->Colors[ImGuiCol_TitleBgActive] = ImVec4(0.15f, 0.15f, 0.15f, 1.0f);
        style->Colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.08f, 0.08f, 0.08f, 1.0f);

        style->Colors[ImGuiCol_Border] = ImVec4(0.02f, 0.45f, 0.90f, 0.85f);
        style->Colors[ImGuiCol_FrameBg] = ImVec4(0.018f, 0.040f, 0.090f, 1.0f);
        style->Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.025f, 0.085f, 0.200f, 1.0f);
        style->Colors[ImGuiCol_FrameBgActive] = ImVec4(0.03f, 0.12f, 0.28f, 1.0f);

        style->Colors[ImGuiCol_ScrollbarBg] = ImVec4(0.1f, 0.1f, 0.1f, 1.0f);
        style->Colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.3f, 0.3f, 0.3f, 1.0f);
        style->Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.4f, 0.4f, 0.4f, 1.0f);
        style->Colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.5f, 0.5f, 0.5f, 1.0f);
        style->Colors[ImGuiCol_Separator] = ImVec4(0.02f, 0.35f, 0.70f, 0.75f);
        style->Colors[ImGuiCol_SeparatorHovered] = ImVec4(0.04f, 0.55f, 0.95f, 1.0f);
        style->Colors[ImGuiCol_SeparatorActive] = ImVec4(0.05f, 0.70f, 1.0f, 1.0f);

        style->Colors[ImGuiCol_Button] = ImVec4(0.012f, 0.035f, 0.080f, 1.0f);
        style->Colors[ImGuiCol_ButtonHovered] = ImVec4(0.02f, 0.18f, 0.45f, 1.0f);
        style->Colors[ImGuiCol_ButtonActive] = ImVec4(0.03f, 0.35f, 0.75f, 1.0f);

        style->Colors[ImGuiCol_Tab] = ImVec4(0.02f, 0.02f, 0.02f, 1.00f);
        style->Colors[ImGuiCol_TabHovered] = ImVec4(0.15f, 0.15f, 0.15f, 1.00f);
        style->Colors[ImGuiCol_TabActive] = ImVec4(0.02f, 0.02f, 0.02f, 1.00f);
        style->Colors[ImGuiCol_TabUnfocused] = ImVec4(0.02f, 0.02f, 0.02f, 1.00f);
        style->Colors[ImGuiCol_TabUnfocusedActive] = ImVec4(0.02f, 0.02f, 0.02f, 1.00f);

        style->Colors[ImGuiCol_Header] = ImVec4(0.02f, 0.02f, 0.02f, 1.00f);
        style->Colors[ImGuiCol_HeaderHovered] = ImVec4(0.15f, 0.15f, 0.15f, 1.00f);
        style->Colors[ImGuiCol_HeaderActive] = ImVec4(0.02f, 0.02f, 0.02f, 1.00f);

        style->Colors[ImGuiCol_ResizeGrip] = ImVec4(0.3f, 0.3f, 0.3f, 1.0f);
        style->Colors[ImGuiCol_ResizeGripHovered] = ImVec4(0.4f, 0.4f, 0.8f, 1.0f);
        style->Colors[ImGuiCol_ResizeGripActive] = ImVec4(0.5f, 0.5f, 1.0f, 1.0f);

        style->Colors[ImGuiCol_CheckMark] = ImVec4(0.8f, 0.4f, 0.4f, 1.0f);
        style->Colors[ImGuiCol_SliderGrab] = ImVec4(0.6f, 0.3f, 0.3f, 1.0f);
        style->Colors[ImGuiCol_SliderGrabActive] = ImVec4(0.8f, 0.4f, 0.4f, 1.0f);

        style->Colors[ImGuiCol_PopupBg] = ImVec4(0.08f, 0.08f, 0.08f, 0.95f);
        style->Colors[ImGuiCol_MenuBarBg] = ImVec4(0.1f, 0.1f, 0.1f, 1.0f);

        style->ScrollbarSize *= 1.0f;

        ImGui_ImplAndroid_Init();
        ImGui_ImplOpenGL3_Init("#version 300 es");
        
        InitTexture();
        
        io.ConfigWindowsMoveFromTitleBarOnly = true;
        io.IniFilename = NULL;

        static const ImWchar full_ranges[] = {
            0x0020, 0x00FF,
            0x0100, 0x024F,
            0x2000, 0x206F,
            0x0400, 0x04FF,
            0x3000, 0x30FF,
            0x31F0, 0x31FF,
            0xFF00, 0xFFEF,
            0x4E00, 0x9FAF,
            0xF000, 0xF3FF,
            0xE000, 0xF8FF,
            0
        };

        static const ImWchar icon_ranges[] = {
            0xF000, 0xF3FF,
            0xE000, 0xF8FF,
            0
        };

        ImFontConfig bodyFont;
        bodyFont.FontDataOwnedByAtlas = false;
        bodyFont.OversampleH = 2;
        bodyFont.OversampleV = 2;
        bodyFont.PixelSnapH  = false;

        ImFontConfig iconMerge;
        iconMerge.MergeMode        = true;
        iconMerge.PixelSnapH       = true;
        iconMerge.OversampleH      = 2;
        iconMerge.OversampleV      = 2;
        iconMerge.FontDataOwnedByAtlas = false;

        io.Fonts->AddFontFromMemoryTTF(
            const_cast<std::uint8_t*>(Custom), sizeof(Custom), 22.f, &bodyFont, full_ranges);
        io.Fonts->AddFontFromMemoryCompressedTTF(
            font_awesome_data1, font_awesome_size1, 22.0f, &iconMerge, icon_ranges);

        F50 = io.Fonts->AddFontFromMemoryTTF(
            const_cast<std::uint8_t*>(Custom), sizeof(Custom), 30.0f, &bodyFont, full_ranges);

        io.Fonts->AddFontFromMemoryCompressedTTF(
            Custom_data, Custom_size, 26.0f, &bodyFont, full_ranges);

        ImGui::GetStyle().ScaleAllSizes(2.0f);
        memset(&Config, 0, sizeof(sConfig));

        Config.sColorsESPPLAYER.LinePLAYER = CREATE_COLOR(255, 0, 0, 255);
        Config.sColorsESPPLAYER.BoxPLAYER = CREATE_COLOR(255, 0, 0, 255);
        Config.sColorsESPPLAYER.NamePLAYER = CREATE_COLOR(255, 0, 0, 255);
        Config.sColorsESPPLAYER.DistancePLAYER = CREATE_COLOR(255, 0, 0, 255);
        Config.sColorsESPPLAYER.HealthPLAYER = CREATE_COLOR(255, 0, 0, 255);
        Config.sColorsESPBOT.LineBOT = CREATE_COLOR(0, 255, 0, 180);
        Config.sColorsESPBOT.BoxBOT = CREATE_COLOR(0, 255, 0, 180);
        Config.sColorsESPBOT.NameBOT = CREATE_COLOR(0, 255, 0, 180);
        Config.sColorsESPBOT.HealthBOT = CREATE_COLOR(0, 255, 0, 180);
        Config.sColorsESPBOT.DistanceBOT = CREATE_COLOR(0, 255, 0, 180);
        Config.sColorsESPOTHERS.PovOTHERS = CREATE_COLOR(225, 0, 0, 180);
		Config.sColorsESPPLAYER.SkeletonPLAYER = CREATE_COLOR(255, 0, 0, 255);
		Config.sColorsESPBOT.SkeletonBOT = CREATE_COLOR(0, 255, 0, 180);

		Config.PskelLine = 2.0f;
		Config.BskelLine = 2.0f;
		Config.ESPMenu.Skeleton = false;
			
        Config.Bline = 2.0f;
        Config.Bbox = 2.0f;
        Config.Pline = 2.0f;
        Config.Pbox = 2.0f;

        Config.ImGuiMenu.g_Initialized = true;
    }

    ImGuiIO *io = &ImGui::GetIO();
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplAndroid_NewFrame(get_width(), get_height());
    ImGui::NewFrame();

static ImVec2 logoPos = ImVec2(500, 20);
static ImVec2 tabPos(110.0f, 150.0f);
static float logoSize = 60.0f;
static float logoOpacitySlider = 0.0f;
static bool isDraggingLogo = false;
static bool isMenuVisible = true;
static bool forceHideLogo = false;
static float menuAnimT       = 1.0f;  
static float menuTargetT     = 1.0f;
static const float kMenuAnimSpeed = 6.5f;

if (!g_HideFromRecord) {
    DrawESP(ImGui::GetBackgroundDrawList(), get_width(), get_height(), get_dpi());
    RenderFloatingInfo(ImGui::GetBackgroundDrawList(), (float)get_width(), (float)get_height());
}

if (!isMenuVisible) {
    if (!forceHideLogo) {
        float baseSize = 60.0f;
        float fontScale = logoSize / baseSize;
        
        float logoRadius = (logoSize * 0.75f) / 2.0f; 
        float fpsGap = 12.0f * fontScale; 
        float fpsWidth = logoSize * 1.65f; 
        float fpsHeight = logoSize * 0.45f; 

        float currentWidth = (logoRadius * 2.0f) + fpsGap + fpsWidth + (10.0f * fontScale);
        float currentHeight = logoSize * 0.75f;

        ImGui::SetNextWindowPos(logoPos, ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(currentWidth, currentHeight));
        ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));

        if (ImGui::Begin("LOGO_NOTARIO", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoBackground)) {
            ImDrawList* drawList = ImGui::GetWindowDrawList();
            ImVec2 winPos = ImGui::GetWindowPos();
            ImVec2 winSize = ImGui::GetWindowSize();

            static ImVec2 logoPressPos(0.0f, 0.0f);
            static bool logoPressActive = false;
            const float logoDragThreshold = 8.0f;

            ImGui::InvisibleButton("##NOTARIODrag", winSize);

            if (ImGui::IsItemActivated()) {
                logoPressPos = ImGui::GetIO().MousePos;
                logoPressActive = true;
                isDraggingLogo = false;
            }

            if (logoPressActive && ImGui::IsItemActive()) {
                const ImVec2 mp = ImGui::GetIO().MousePos;
                const float dx = mp.x - logoPressPos.x;
                const float dy = mp.y - logoPressPos.y;

                if (!isDraggingLogo &&
                    (dx * dx + dy * dy) > logoDragThreshold * logoDragThreshold) {
                    isDraggingLogo = true;
                }

                if (isDraggingLogo) {
                    const ImVec2 delta = ImGui::GetIO().MouseDelta;
                    logoPos.x += delta.x;
                    logoPos.y += delta.y;
                }
            }

            if (ImGui::IsItemDeactivated()) {
                if (logoPressActive && !isDraggingLogo) {
                    forceHideLogo = false;
                    isMenuVisible = true;
                }
                logoPressActive = false;
                isDraggingLogo = false;
            }

            float menuCloseT = 1.0f - menuAnimT; 
            float alphaCalculated = ((100.0f - logoOpacitySlider) / 100.0f) * menuCloseT;
            ImU32 skyBlueColor = ImColor(0.35f, 0.75f, 1.0f, alphaCalculated); 
            ImU32 darkBgColor = ImColor(0.05f, 0.05f, 0.05f, 0.85f * alphaCalculated);

            ImVec2 logoCenter = ImVec2(winPos.x + logoRadius + (4.0f * fontScale), winPos.y + (currentHeight / 2.0f));
            
            drawList->AddCircleFilled(logoCenter, logoRadius, darkBgColor);
            drawList->AddCircle(logoCenter, logoRadius, skyBlueColor, 0, 2.0f * fontScale);

            if (LogoIcon.textureId != 0) {
                ImVec2 iconMin = ImVec2(logoCenter.x - logoRadius + 2.0f, logoCenter.y - logoRadius + 2.0f);
                ImVec2 iconMax = ImVec2(logoCenter.x + logoRadius - 2.0f, logoCenter.y + logoRadius - 2.0f);
                drawList->AddImageRounded(LogoIcon.textureId, iconMin, iconMax, ImVec2(0, 0), ImVec2(1, 1), ImColor(1.0f, 1.0f, 1.0f, alphaCalculated), logoRadius);
            }

            ImVec2 fpsMin = ImVec2(logoCenter.x + logoRadius + fpsGap, logoCenter.y - (fpsHeight / 2.0f));
            ImVec2 fpsMax = ImVec2(fpsMin.x + fpsWidth, fpsMin.y + fpsHeight);
            float fpsRadius = fpsHeight / 2.0f;

            drawList->AddRectFilled(fpsMin, fpsMax, darkBgColor, fpsRadius);
            drawList->AddRect(fpsMin, fpsMax, skyBlueColor, fpsRadius, 0, 1.2f * fontScale);

            ImGuiIO& io = ImGui::GetIO();
            char fpsText[32];
            std::snprintf(fpsText, sizeof(fpsText), "%.0f FPS", io.Framerate);
            for (int i = 0; fpsText[i]; ++i) fpsText[i] = (char)std::toupper((unsigned char)fpsText[i]);

            ImFont* targetFont = nullptr;
            if (!io.Fonts->Fonts.empty()) {
                targetFont = io.Fonts->Fonts[0]; 
            }

            if (targetFont) {
                float fontSize = 13.0f * fontScale;
                float shadowOffset = 1.2f * fontScale;
                ImVec2 totalSz = targetFont->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, fpsText);
                float textX = fpsMin.x + (fpsWidth - totalSz.x) * 0.5f;
                float textY = fpsMin.y + (fpsHeight - fontSize) * 0.5f - 0.5f;
                drawList->AddText(targetFont, fontSize,
                    ImVec2(textX + shadowOffset, textY + shadowOffset),
                    ImColor(0.0f, 0.0f, 0.0f, 0.7f * alphaCalculated), fpsText);
                drawList->AddText(targetFont, fontSize,
                    ImVec2(textX, textY),
                    ImColor(0.95f, 0.95f, 0.95f, alphaCalculated), fpsText);
            }
        }
        ImGui::End();
        ImGui::PopStyleColor(1);
        ImGui::PopStyleVar(2);
    } else {
        ImGuiIO& io = ImGui::GetIO();
        float triggerWidth = 250.0f;
        float triggerHeight = 80.0f;
        float triggerX = (io.DisplaySize.x - triggerWidth) / 2.0f;

        if (ImGui::IsMouseClicked(0)) {
            ImVec2 m = io.MousePos;
            if (m.x >= triggerX && m.x <= triggerX + triggerWidth && m.y >= 0 && m.y <= triggerHeight) {
                forceHideLogo = false;
                isMenuVisible = true;
            }
        }
    }
}

static float t = 0.0f;
t += ImGui::GetIO().DeltaTime;

{
    float dt = ImGui::GetIO().DeltaTime;
    menuTargetT = isMenuVisible ? 1.0f : 0.0f;
    float diff = menuTargetT - menuAnimT;
    menuAnimT += diff * std::min(1.0f, kMenuAnimSpeed * dt);
    if (fabsf(diff) < 0.001f) menuAnimT = menuTargetT; 
}

static bool g_nbLoginDone = false;

if (isMenuVisible) {
    ImVec2 center = ImVec2(ImGui::GetIO().DisplaySize.x * 0.5f, ImGui::GetIO().DisplaySize.y * 0.5f);
    ImGui::SetNextWindowPos(center, ImGuiCond_FirstUseEver, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(880, 510), ImGuiCond_Once);

    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 15.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);

    if (ImGui::Begin("##NULL-BYTE_AuthRoot", &isMenuVisible, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize)) {
        ImDrawList* drawList = ImGui::GetWindowDrawList();
        ImVec2 winPos = ImGui::GetWindowPos();
        ImVec2 winSize = ImGui::GetWindowSize();
        

        
        
        
        
        if (!g_nbLoginDone) {
            const float bt = (float)ImGui::GetTime();
            const ImVec2 bgCenter(
                winPos.x + winSize.x * 0.5f,
                winPos.y + winSize.y * 0.5f
            );
            
            for (int i = 0; i < 5; ++i) {
                float a = bt * (0.10f + i * 0.012f) + i * 0.91f;
                float rx = winSize.x * (0.18f + i * 0.035f);
                float ry = winSize.y * (0.20f + i * 0.025f);
                ImVec2 haze(
                    bgCenter.x + cosf(a) * rx,
                    bgCenter.y + sinf(a * 1.17f) * ry
                );
                float r = 28.0f + 10.0f * sinf(bt * 0.8f + i);
                drawList->AddCircleFilled(
                    haze, r, IM_COL32(8, 90, 180, 11), 32
                );
            }

            {
                const float edgeInset = 18.0f;
                const float ex0 = winPos.x + edgeInset, ey0 = winPos.y + edgeInset;
                const float ex1 = winPos.x + winSize.x - edgeInset;
                const float ey1 = winPos.y + winSize.y - edgeInset;
                const float eW = ex1 - ex0, eH = ey1 - ey0;
                const float ePerim = 2.0f * (eW + eH);
                const float sweepW = ePerim * 0.22f;
                float eSweep = fmodf(bt * 280.0f, ePerim);

                auto NeonEdgeLine = [&](float eStart, float eLen, ImVec2 pa, ImVec2 pb) {
                    float sA = eSweep, sB = eSweep + sweepW;
                    float eA2 = eStart, eB2 = eStart + eLen;
                    auto DrawSeg = [&](float oA, float oB) {
                        if (oA >= oB) return;
                        float t0 = (oA - eA2) / eLen;
                        float t1 = (oB - eA2) / eLen;
                        ImVec2 p0(pa.x + (pb.x - pa.x) * t0, pa.y + (pb.y - pa.y) * t0);
                        ImVec2 p1(pa.x + (pb.x - pa.x) * t1, pa.y + (pb.y - pa.y) * t1);
                        float midT = (t0 + t1) * 0.5f;
                        int alpha = (int)(55.0f * (1.0f - fabsf(midT - 0.5f) * 2.0f));
                        if (alpha > 0)
                            drawList->AddLine(p0, p1, IM_COL32(40, 160, 255, 55), 2.8f);
                    };
                    DrawSeg((sA > eA2) ? sA : eA2, (sB < eB2) ? sB : eB2);
                    if (sB > ePerim) {
                        float wa = 0.0f, wb = sB - ePerim;
                        DrawSeg((wa > eA2) ? wa : eA2, (wb < eB2) ? wb : eB2);
                    }
                };
                NeonEdgeLine(0,        eW, ImVec2(ex0,ey0), ImVec2(ex1,ey0));
                NeonEdgeLine(eW,       eH, ImVec2(ex1,ey0), ImVec2(ex1,ey1));
                NeonEdgeLine(eW+eH,    eW, ImVec2(ex1,ey1), ImVec2(ex0,ey1));
                NeonEdgeLine(eW+eH+eW, eH, ImVec2(ex0,ey1), ImVec2(ex0,ey0));
            }

            for (int c = 0; c < 4; ++c) {
                float cx2 = (c == 0 || c == 3) ? winPos.x + 30.0f : winPos.x + winSize.x - 30.0f;
                float cy2 = (c < 2) ? winPos.y + 30.0f : winPos.y + winSize.y - 30.0f;
                float arcStart = bt * (c % 2 == 0 ? 0.6f : -0.5f) + c * IM_PI * 0.5f;
                drawList->PathArcTo(ImVec2(cx2, cy2), 22.0f + 4.0f * sinf(bt + c),
                                    arcStart, arcStart + 1.1f, 20);
                drawList->PathStroke(IM_COL32(20, 140, 255, 38), false, 2.5f);
            }

            const int particleCount = 28;
            ImVec2 pts[particleCount];

            for (int i = 0; i < particleCount; ++i) {
                float fi = (float)i;
                float xBase = fmodf(fi * 83.0f, winSize.x - 30.0f) + 15.0f;
                float yBase = fmodf(fi * 47.0f, winSize.y - 30.0f) + 15.0f;

                float x = xBase
                    + sinf(bt * (0.22f + (i % 5) * 0.025f) + fi) * 28.0f
                    + cosf(bt * 0.11f + fi * 0.7f) * 12.0f;
                float y = yBase
                    + cosf(bt * (0.19f + (i % 4) * 0.022f) + fi * 0.8f) * 22.0f
                    + sinf(bt * 0.13f + fi) * 10.0f;

                x = winPos.x + fmodf(x - winPos.x + winSize.x * 4.0f, winSize.x);
                y = winPos.y + fmodf(y - winPos.y + winSize.y * 4.0f, winSize.y);
                pts[i] = ImVec2(x, y);

                int alpha = 35 + (int)(25.0f * (0.5f + 0.5f * sinf(bt * 1.4f + fi)));
                drawList->AddCircleFilled(
                    pts[i], 1.4f + (i % 3) * 0.45f,
                    IM_COL32(18, 150, 255, alpha), 12
                );
            }

            static constexpr float kConnectR2 = 78.0f * 78.0f;
            static constexpr float kConnectRInv = 1.0f / 78.0f;
            for (int i = 0; i < particleCount; ++i) {
                for (int j = i + 1; j < particleCount; ++j) {
                    float dx = pts[i].x - pts[j].x;
                    float dy = pts[i].y - pts[j].y;
                    float dist2 = dx * dx + dy * dy;
                    if (dist2 < kConnectR2) {
                        float dist = sqrtf(dist2);
                        int alpha = (int)(34.0f * (1.0f - dist * kConnectRInv));
                        drawList->AddLine(
                            pts[i], pts[j],
                            IM_COL32(8, 120, 210, alpha), 0.75f
                        );
                    }
                }
            }

            float sweep = fmodf(bt * 70.0f, winSize.x + 260.0f) - 130.0f;
            drawList->AddLine(
                ImVec2(winPos.x + sweep, winPos.y + 45.0f),
                ImVec2(winPos.x + sweep + 210.0f, winPos.y + winSize.y - 25.0f),
                IM_COL32(18, 140, 255, 18), 2.0f
            );
        }

        float t_val = (float)ImGui::GetTime();
        float pulse = (sinf(t_val * 3.0f) * 0.5f) + 0.5f;
        ImVec4 glowColor = ImVec4(0.0f, 0.7f + (pulse * 0.3f), 1.0f, 1.0f);
        ImU32 activeColorU32 = ImGui::GetColorU32(glowColor);

        static bool isLogin = false;
        static std::string err;
        static char s[64] = "";
        static bool isProcessing = false;
        static bool keyInitialized = false;
        static bool isAutoLoggingIn = false;
        static int loginFrameDelay = 0;

        if (!keyInitialized) {
            std::string storedKey = loadKeyFromFile();
            if (!storedKey.empty()) {
                strncpy(s, storedKey.c_str(), sizeof(s) - 1);
                isAutoLoggingIn = true;
            }
            keyInitialized = true;
        }

        if (isAutoLoggingIn) {
            static float progress = 0.0f;
            progress += ImGui::GetIO().DeltaTime * 0.40f;
            if (progress > 1.0f) progress = 1.0f;

            const char* logs[] = { "Checking server connection", "Hardware ID validated", "Bypassing system integrity", "Loading NULL-BYTE modules", "Injection successful", "System is ready" };
            
            int logIdx = (int)(progress * 5.9f);
            float autoW = 480.0f;
            ImGui::SetCursorPos(ImVec2((winSize.x - autoW) * 0.5f, winSize.y * 0.30f));
            
            ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.04f, 0.07f, 0.12f, 0.8f));
            ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 12.0f);
            ImGui::BeginChild("AutoLoginVessel", ImVec2(autoW, 220), true);
            {
                ImGui::SetCursorPos(ImVec2(20, 20));
                ImGui::TextColored(glowColor, "System Logs");
                
                ImGui::SetCursorPosX(20);
                ImGui::BeginChild("InnerLogs", ImVec2(autoW - 40, 100), false, ImGuiWindowFlags_NoScrollbar);
                {
                    int dotsCount = ((int)(t_val * 3.0f)) % 4;
                    const char* dotsStr = (dotsCount == 1) ? "." : (dotsCount == 2) ? ".." : (dotsCount == 3) ? "..." : "";

                    for (int i = 0; i <= logIdx && i < 6; i++) {
                        ImGui::TextColored(glowColor, ">> ");
                        ImGui::SameLine(0, 0);
                        
                        if (i == logIdx && progress < 1.0f) {
                            ImGui::TextColored(ImVec4(0.9f, 0.9f, 0.9f, 1.0f), "%s", logs[i]);
                            ImGui::SameLine(0, 0);
                            ImGui::TextColored(glowColor, "%s", dotsStr);
                        } 
                        else if (i < logIdx || progress >= 1.0f) {
                            ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.5f, 1.0f), "%s [Success]", logs[i]);
                        }
                    }
                    ImGui::SetScrollHereY(1.0f);
                }
                ImGui::EndChild();

                ImGui::SetCursorPos(ImVec2(20, 160));
                ImGui::PushStyleColor(ImGuiCol_PlotHistogram, activeColorU32);
                ImGui::ProgressBar(progress, ImVec2(autoW - 40, 10), "");
                ImGui::PopStyleColor();
                
                char pText[32]; sprintf(pText, "Secure Injecton: %d%%", (int)(progress * 100));
                ImGui::SetCursorPosX((autoW - ImGui::CalcTextSize(pText).x) * 0.5f);
                ImGui::TextColored(ImVec4(glowColor.x, glowColor.y, glowColor.z, 0.7f), "%s", pText);
            }
            ImGui::EndChild();
            ImGui::PopStyleVar();
            ImGui::PopStyleColor();

            if (progress >= 1.0f) {
                loginFrameDelay++;
                if (loginFrameDelay > 10) {
                    std::string result = Login(s);
                    if (result == std::string(OBFUSCATE("OK"))) {
                        saveKeyToFile(s);
                        isLogin = true;
                        g_nbLoginDone = true;
                        isAutoLoggingIn = false;
                        IntegrityGuard::ig_complete_login();
                    } else {
                        err = result.empty() ? SG_ENCRYPT("Auth failed. Try again.") : result;
                        isAutoLoggingIn = false;
                    }
                    loginFrameDelay = 0;
                    progress = 0.0f;
                }
            }
        } 
        else if (!isLogin) {
            ImVec4 rgbColor = ImVec4((sin(t_val) * 0.5f + 0.5f), (sin(t_val + 2.094f) * 0.5f + 0.5f), (sin(t_val + 4.188f) * 0.5f + 0.5f), 1.0f);
            float loginW = 420.0f;
            float loginH = 300.0f;
            ImGui::SetCursorPos(ImVec2((winSize.x - loginW) * 0.5f, (winSize.y - loginH) * 0.5f));
            
            ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.04f, 0.08f, 0.15f, 0.9f));
            ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 15.0f);
            
            if (ImGui::BeginChild("LoginVessel", ImVec2(loginW, loginH), true, ImGuiWindowFlags_NoScrollbar)) {
                const char* nbAuthTitle = "Null-Byte Authentication";
                float nbAuthHeaderW = ImGui::CalcTextSize(nbAuthTitle).x;
                ImGui::SetCursorPosY(35.0f);
                ImGui::SetCursorPosX((loginW - nbAuthHeaderW) * 0.5f);
                ImGui::TextColored(rgbColor, "%s", nbAuthTitle);
                
                ImGui::SetCursorPos(ImVec2(30.0f, 82.0f));
                ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.7f, 1.0f), "License Key");
                
                ImGui::SetCursorPosX(30.0f);
                ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 5.0f);
                ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8.0f, 8.0f));
                ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.06f, 0.10f, 0.20f, 1.0f));
                ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.10f, 0.50f, 0.90f, 0.80f));
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
                ImGui::PushItemWidth(loginW - 60.0f);
                ImGui::InputTextWithHint("##key", "Insert your access key here...", s, sizeof(s));
                ImGui::PopItemWidth();
                ImGui::PopStyleColor(3);
                ImGui::PopStyleVar();
                
                ImGui::SetCursorPos(ImVec2(30.0f, 160.0f));
                float btnWidth = (loginW - 70.0f) * 0.5f;
                
                if (isProcessing) {
                    ImGui::Button("Authenticating...", ImVec2(loginW - 60.0f, 45.0f));
                    loginFrameDelay++;
                    if (loginFrameDelay > 5) {
                        std::string result = Login(s);
                        if (result == std::string(OBFUSCATE("OK"))) {
                            saveKeyToFile(s);
                            isLogin = true;
                            g_nbLoginDone = true;
                            IntegrityGuard::ig_complete_login();
                        } else {
                            err = result.empty() ? SG_ENCRYPT("Auth failed. Try again.") : result;
                        }
                        isProcessing = false;
                        loginFrameDelay = 0;
                    }
                } else {
                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.05f, 0.12f, 0.28f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.10f, 0.28f, 0.60f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.15f, 0.40f, 0.85f, 1.0f));
                    if (ImGui::Button("Paste", ImVec2(btnWidth, 45.0f))) {
                        std::string key = getClipboard();
                        strncpy(s, key.c_str(), sizeof(s) - 1);
                        s[sizeof(s) - 1] = '\0';
                    }
                    ImGui::SameLine(0, 10.0f);
                    if (ImGui::Button("Login", ImVec2(btnWidth, 45.0f))) {
                        if (strlen(s) == 0) {
                            err = "Please enter a valid license.";
                        } else {
                            isProcessing = true;
                            loginFrameDelay = 0;
                        }
                    }
                    ImGui::PopStyleColor(3);
                }
                ImGui::PopStyleVar();

                if (!err.empty() && err != "OK") {
                ImGui::SetCursorPosY(220.0f);
                ImGui::SetCursorPosX(30.0f);
                ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
                ImGui::BeginChild("ErrScroll", ImVec2(loginW - 60.0f, 40.0f), false, ImGuiWindowFlags_HorizontalScrollbar);
                ImGui::TextColored(ImVec4(1.0f, 0.3f, 0.3f, 1.0f), "%s", err.c_str());
                ImGui::EndChild();
                ImGui::PopStyleColor();
                }

                ImGui::SetCursorPosY(265.0f);
                ImGui::SetCursorPosX((loginW - ImGui::CalcTextSize(ICON_FA_TELEGRAM " @qqxaii").x) * 0.5f);
                ImGui::TextDisabled(ICON_FA_TELEGRAM " @qqxaii");
            }
            ImGui::EndChild();
            ImGui::PopStyleVar();
            ImGui::PopStyleColor();
        }
        else {
        
            static int tamperFrameCount = 0;
            static int tamperCleanCount = 0;
            bool tamperNow = IntegrityGuard::ig_tamper_detected() ||
                             (!IntegrityGuard::ig_is_authenticated());
            if (tamperNow) {
                ++tamperFrameCount;
                tamperCleanCount = 0;
            } else {
                ++tamperCleanCount;
                if (tamperCleanCount >= 600 && tamperFrameCount > 0) {
                    --tamperFrameCount;
                    tamperCleanCount = 0;
                }
            }
            if (tamperFrameCount >= 3600) {
                isLogin = false;
                bValid  = false;
                tamperFrameCount = 0;
                tamperCleanCount = 0;
                IntegrityGuard::ig_seal_shutdown(true);
            }

            static int tab = 1;           
            static ImVec2 mainPos(520.0f, 135.0f);
            static bool tabPosInitialized = false;
            static bool mainPosInitialized = false;
            static bool tabDragging = false;
            static ImVec2 tabDragOffset(0.0f, 0.0f);
            static bool mainDragging = false;
            static ImVec2 mainDragOffset(0.0f, 0.0f);

            ImGuiIO& uiIO = ImGui::GetIO();
            const ImVec2 display = uiIO.DisplaySize;

            if (!tabPosInitialized) {
                tabPos = ImVec2(
                    std::max(20.0f, display.x * 0.5f - 400.0f),
                    std::max(20.0f, display.y * 0.5f - 150.0f)
                );
                tabPosInitialized = true;
            }

            if (!mainPosInitialized) {
                mainPos = ImVec2(
                    std::max(20.0f, display.x * 0.5f + 20.0f),
                    std::max(20.0f, display.y * 0.5f - 205.0f)
                );
                mainPosInitialized = true;
            }

            
            
            
            {
                const float tabWindowW = 300.0f;
                const float tabWindowH = 330.0f;
                const float cxLocal = tabWindowW * 0.50f;
                const float cyLocal = 146.0f;
                const float outerR = 120.0f;
                const float itemR = 88.0f;
                const float centerR = 43.0f;

                ImGui::SetNextWindowPos(tabPos, ImGuiCond_Always);
                ImGui::SetNextWindowSize(ImVec2(tabWindowW, tabWindowH), ImGuiCond_Always);
                ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0, 0, 0, 0));
                ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0, 0, 0, 0));
                ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
                ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);

                if (ImGui::Begin(
                    "##NULL-BYTE_FloatingTab",
                    nullptr,
                    ImGuiWindowFlags_NoTitleBar |
                    ImGuiWindowFlags_NoResize |
                    ImGuiWindowFlags_NoMove |
                    ImGuiWindowFlags_NoScrollbar |
                    ImGuiWindowFlags_NoCollapse |
                    ImGuiWindowFlags_NoSavedSettings |
                    ImGuiWindowFlags_NoBackground
                )) {
                    ImDrawList* tabDL = ImGui::GetWindowDrawList();
                    const ImVec2 tabWP = ImGui::GetWindowPos();

                    const float rt = (float)ImGui::GetTime();
                    const float wheelAngle = fmodf(rt * 0.72f, IM_PI * 2.0f);
                    const float pulse = 0.5f + 0.5f * sinf(rt * 2.8f);

                    const float cx = tabWP.x + cxLocal;
                    const float cy = tabWP.y + cyLocal;

                    static ImVec2 tabDragAnchor(0.0f, 0.0f);
                    static bool tabDragReady = false;
                    static bool tabDraggedThisClick = false;
                    const float kDragThresh = 8.0f;

                    const bool radialWindowHovered = ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);
                    if (radialWindowHovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
                        tabDraggedThisClick = false;

                        const ImVec2 mp = ImGui::GetMousePos();
                        const float dx = mp.x - cx;
                        const float dy = mp.y - cy;
                        const float dist2 = dx * dx + dy * dy;
                        const float dragRadius = outerR + 18.0f;

                        if (dist2 <= dragRadius * dragRadius) {
                            tabDragReady = true;
                            tabDragAnchor = mp;
                            tabDragOffset = ImVec2(
                                mp.x - tabPos.x,
                                mp.y - tabPos.y
                            );
                        } else {
                            tabDragReady = false;
                        }
                    }

                    if (tabDragReady && ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
                        const ImVec2 mp = ImGui::GetMousePos();
                        const float mdx = mp.x - tabDragAnchor.x;
                        const float mdy = mp.y - tabDragAnchor.y;

                        if (!tabDragging &&
                            (mdx * mdx + mdy * mdy) > kDragThresh * kDragThresh) {
                            tabDragging = true;
                            tabDraggedThisClick = true;
                        }

                        if (tabDragging) {
                            tabPos = ImVec2(
                                mp.x - tabDragOffset.x,
                                mp.y - tabDragOffset.y
                            );
                        }
                    }

                    
                    int radialAlpha = (int)(menuAnimT * 32.0f);
                    int radialBorderAlpha = (int)(menuAnimT * 90.0f);

                    tabDL->AddCircleFilled(
                        ImVec2(cx, cy),
                        outerR + 12.0f,
                        IM_COL32(0, 40, 80, radialAlpha > 32 ? 32 : radialAlpha),
                        96
                    );

                    tabDL->AddCircle(
                        ImVec2(cx, cy),
                        outerR + 7.0f,
                        IM_COL32(5, 100, 180, 90),
                        96, 2.0f
                    );

                    tabDL->AddCircle(
                        ImVec2(cx, cy),
                        outerR,
                        IM_COL32(18, 160, 255, (int)(145 + pulse * 85)),
                        96, 1.7f
                    );

                    for (int i = 0; i < 12; ++i) {
                        const float a = wheelAngle + (2.0f * IM_PI / 12.0f) * i;
                        const float a2 = a + 0.13f;
                        tabDL->AddLine(
                            ImVec2(
                                cx + cosf(a) * (outerR + 3.0f),
                                cy + sinf(a) * (outerR + 3.0f)
                            ),
                            ImVec2(
                                cx + cosf(a2) * (outerR + 3.0f),
                                cy + sinf(a2) * (outerR + 3.0f)
                            ),
                            IM_COL32(34, 180, 255, 190), 2.0f
                        );
                    }

                    const char* radialIcons[] = {
                        ICON_FA_HOME,
                        ICON_FA_LOW_VISION,
                        ICON_FA_DATABASE,
                        ICON_FA_GAVEL,
                        ICON_FA_SYNC,
                        ICON_FA_COGS
                    };

                    const char* radialNames[] = {
                        "HOME", "ESP", "MEMORY", "EXTRA", "SKINS", "SETTING"
                    };

                    const int radialIds[] = { 1, 2, 3, 4, 5, 6 };

                    
                    
                    for (int i = 0; i < 6; ++i) {
                        const float a =
                            -IM_PI * 0.5f +
                            (2.0f * IM_PI / 6.0f) * i +
                            wheelAngle;

                        const ImVec2 itemCenter(
                            cx + cosf(a) * itemR,
                            cy + sinf(a) * itemR
                        );

                        const bool active = (tab == radialIds[i]);
                        const float tabR = active ? 31.0f : 29.0f;

                        tabDL->AddCircleFilled(
                            itemCenter,
                            tabR,
                            active
                                ? IM_COL32(5, 70, 150, 225)
                                : IM_COL32(3, 10, 20, 215),
                            48
                        );

                        tabDL->AddCircle(
                            itemCenter,
                            tabR,
                            active
                                ? IM_COL32(28, 180, 255, 255)
                                : IM_COL32(8, 80, 150, 185),
                            48,
                            active ? 2.0f : 1.2f
                        );

                        
                            const float iconScale = 0.78f;
                        const float textScale = 0.62f;
                        const ImVec2 drawCenter = itemCenter;

                        ImFont* font = ImGui::GetFont();
                        const ImVec2 iconSz = font->CalcTextSizeA(
                            ImGui::GetFontSize() * iconScale,
                            FLT_MAX, 0.0f, radialIcons[i]
                        );
                        const ImVec2 nameSz = font->CalcTextSizeA(
                            ImGui::GetFontSize() * textScale,
                            FLT_MAX, 0.0f, radialNames[i]
                        );

                        tabDL->AddText(
                            font,
                            ImGui::GetFontSize() * iconScale,
                            ImVec2(
                                drawCenter.x - iconSz.x * 0.5f,
                                drawCenter.y - 14.0f
                            ),
                            active
                                ? IM_COL32(235, 248, 255, 255)
                                : IM_COL32(200, 218, 228, 245),
                            radialIcons[i]
                        );

                        tabDL->AddText(
                            font,
                            ImGui::GetFontSize() * textScale,
                            ImVec2(
                                drawCenter.x - nameSz.x * 0.5f,
                                drawCenter.y + 5.0f
                            ),
                            active
                                ? IM_COL32(78, 200, 255, 255)
                                : IM_COL32(160, 185, 205, 235),
                            radialNames[i]
                        );

                        ImGui::SetCursorScreenPos(
                            ImVec2(itemCenter.x - 36.0f, itemCenter.y - 36.0f)
                        );

                        char tabId[64];
                        snprintf(
                            tabId,
                            sizeof(tabId),
                            "##NULL-BYTE_Radial_%d",
                            radialIds[i]
                        );

                        if (ImGui::InvisibleButton(tabId, ImVec2(72.0f, 72.0f)) && !tabDraggedThisClick) {
                            tab = radialIds[i];
                        }

                        if (ImGui::IsItemHovered()) {
                            tabDL->AddCircle(
                                itemCenter,
                                tabR + 5.0f + 2.0f * pulse,
                                IM_COL32(45, 190, 255, 120),
                                48, 1.2f
                            );
                        }
                    }

                    
                    
                    
                    for (int i = 0; i < 3; ++i) {
                        const float startA =
                            wheelAngle + i * (2.0f * IM_PI / 3.0f);

                        tabDL->PathArcTo(
                            ImVec2(cx, cy),
                            centerR + 5.0f + i * 5.0f,
                            startA,
                            startA + 1.0f + i * 0.22f,
                            28
                        );

                        tabDL->PathStroke(
                            IM_COL32(18, 165, 255, 220 - i * 45),
                            false,
                            2.2f - i * 0.35f
                        );
                    }

                    tabDL->AddCircleFilled(
                        ImVec2(cx, cy),
                        centerR,
                        IM_COL32(5, 2, 8, 245),
                        64
                    );

                    tabDL->AddCircle(
                        ImVec2(cx, cy),
                        centerR,
                        IM_COL32(28, 160, 255, 255),
                        64, 2.0f
                    );

                    if (LogoIcon.textureId != 0) {
                        tabDL->AddImageRounded(
                            LogoIcon.textureId,
                            ImVec2(
                                cx - centerR + 5.0f,
                                cy - centerR + 5.0f
                            ),
                            ImVec2(
                                cx + centerR - 5.0f,
                                cy + centerR - 5.0f
                            ),
                            ImVec2(0, 0),
                            ImVec2(1, 1),
                            IM_COL32(255, 255, 255, 255),
                            centerR - 5.0f
                        );
                    } else {
                        static ImVec2 logoText = ImVec2(-1.0f, 0.0f);
                        if (logoText.x < 0.0f) logoText = ImGui::CalcTextSize("NULL-BYTE");

                        tabDL->AddText(
                            ImVec2(
                                cx - logoText.x * 0.5f,
                                cy - logoText.y * 0.5f
                            ),
                            IM_COL32(50, 180, 255, 255),
                            "NULL-BYTE"
                        );
                    }

                    const float dotA = -wheelAngle * 2.0f;
                    tabDL->AddCircleFilled(
                        ImVec2(
                            cx + cosf(dotA) * (centerR + 12.0f),
                            cy + sinf(dotA) * (centerR + 12.0f)
                        ),
                        3.0f,
                        IM_COL32(65, 190, 255, 230),
                        16
                    );

                    static const char* hint = "SELECT MODULE";
                    static ImVec2 hs = ImVec2(-1.0f, 0.0f);
                    if (hs.x < 0.0f) hs = ImGui::CalcTextSize(hint);

                    tabDL->AddText(
                        ImVec2(
                            cx - hs.x * 0.5f,
                            cy + outerR + 23.0f
                        ),
                        IM_COL32(165, 125, 175, 180),
                        hint
                    );

                    
                    
                    ImGui::SetCursorScreenPos(
                        ImVec2(cx - centerR, cy - centerR)
                    );

                    if (ImGui::InvisibleButton(
                        "##NULL-BYTE_CenterToggle",
                        ImVec2(centerR * 2.0f, centerR * 2.0f)
                    ) && !tabDraggedThisClick) {
                        forceHideLogo = false;
                        isMenuVisible = false;
                    }

                    if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
                        tabDragging = false;
                        tabDragReady = false;
                        tabDraggedThisClick = false;
                    }
                }

                ImGui::End();
                ImGui::PopStyleVar(2);
                ImGui::PopStyleColor(2);
            }

            
            
            
            {
                const float mainW = 720.0f;
                const float mainH = 450.0f;
                const float headerHeight = 42.0f;

                ImGui::SetNextWindowPos(mainPos, ImGuiCond_Always);
                ImGui::SetNextWindowSize(ImVec2(mainW, mainH), ImGuiCond_Always);

                ImGui::PushStyleColor(
                    ImGuiCol_WindowBg,
                    ImVec4(0, 0, 0, 0)
                );
                ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
                ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);

                if (ImGui::Begin(
                    "NULL-BYTE##MainMenu",
                    nullptr,
                    ImGuiWindowFlags_NoTitleBar |
                    ImGuiWindowFlags_NoResize |
                    ImGuiWindowFlags_NoMove |
                    ImGuiWindowFlags_NoCollapse |
                    ImGuiWindowFlags_NoScrollbar |
                    ImGuiWindowFlags_NoSavedSettings |
                    ImGuiWindowFlags_NoBackground
                )) {
                    ImDrawList* mainDL = ImGui::GetWindowDrawList();
                    const ImVec2 mainWP = ImGui::GetWindowPos();
                    const ImVec2 mainWS = ImGui::GetWindowSize();

                    const float now = (float)ImGui::GetTime();
                    const float pulse =
                        0.5f + 0.5f * sinf(now * 3.0f);
                    const float sweep =
                        fmodf(now * 110.0f, mainWS.x + 80.0f);

                    
                    mainDL->AddRectFilled(
                        mainWP,
                        ImVec2(
                            mainWP.x + mainWS.x,
                            mainWP.y + mainWS.y
                        ),
                        IM_COL32(4, 2, 7, 248),
                        10.0f
                    );

                    mainDL->AddRect(
                        ImVec2(mainWP.x + 2.0f, mainWP.y + 2.0f),
                        ImVec2(
                            mainWP.x + mainWS.x - 2.0f,
                            mainWP.y + mainWS.y - 2.0f
                        ),
                        IM_COL32(0, 70, 140, 130),
                        10.0f, 0, 3.0f
                    );

                    {
                        float breathA = 0.55f + 0.45f * sinf(now * 2.1f);
                        int borderAlpha = (int)(160 + breathA * 90);
                        mainDL->AddRect(
                            ImVec2(mainWP.x + 5.0f, mainWP.y + 5.0f),
                            ImVec2(
                                mainWP.x + mainWS.x - 5.0f,
                                mainWP.y + mainWS.y - 5.0f
                            ),
                            IM_COL32(0, 150, 255, borderAlpha),
                            8.0f, 0, 1.5f + breathA * 0.8f
                        );

                        const float perimeter = 2.0f * (mainWS.x + mainWS.y);
                        const float sweepLen  = perimeter * 0.18f; 
                        float sweepPos = fmodf(now * 320.0f, perimeter);

                        auto DrawBorderSweep = [&](float edgeStart, float edgeLen,
                                                    ImVec2 a, ImVec2 b) {
                            float sA = sweepPos,          sB = sweepPos + sweepLen;
                            float eA = edgeStart,         eB = edgeStart + edgeLen;
                            float oA = (sA > eA) ? sA : eA;
                            float oB = (sB < eB) ? sB : eB;

                            if (sB > perimeter) {
                                float ws = 0.0f, we = sB - perimeter;
                                float woA = (ws > eA) ? ws : eA;
                                float woB = (we < eB) ? we : eB;
                                if (woA < woB) {
                                    float t0 = (woA - eA) / edgeLen;
                                    float t1 = (woB - eA) / edgeLen;
                                    ImVec2 p0(a.x + (b.x - a.x) * t0, a.y + (b.y - a.y) * t0);
                                    ImVec2 p1(a.x + (b.x - a.x) * t1, a.y + (b.y - a.y) * t1);
                                    mainDL->AddLine(p0, p1, IM_COL32(80, 180, 255, 240), 3.5f);
                                }
                            }
                            if (oA >= oB) return;
                            float t0 = (oA - eA) / edgeLen;
                            float t1 = (oB - eA) / edgeLen;
                            ImVec2 p0(a.x + (b.x - a.x) * t0, a.y + (b.y - a.y) * t0);
                            ImVec2 p1(a.x + (b.x - a.x) * t1, a.y + (b.y - a.y) * t1);
                            mainDL->AddLine(p0, p1, IM_COL32(80, 180, 255, 240), 3.5f);
                        };

                        const float bx0 = mainWP.x + 5.0f, by0 = mainWP.y + 5.0f;
                        const float bx1 = mainWP.x + mainWS.x - 5.0f;
                        const float by1 = mainWP.y + mainWS.y - 5.0f;
                        const float W   = bx1 - bx0, H = by1 - by0;
                        
                        DrawBorderSweep(0,           W, ImVec2(bx0,by0), ImVec2(bx1,by0));
                        DrawBorderSweep(W,           H, ImVec2(bx1,by0), ImVec2(bx1,by1));
                        DrawBorderSweep(W+H,         W, ImVec2(bx1,by1), ImVec2(bx0,by1));
                        DrawBorderSweep(W+H+W,       H, ImVec2(bx0,by1), ImVec2(bx0,by0));
                    }

                    const float sx = mainWP.x + sweep - 40.0f;
                    mainDL->AddLine(
                        ImVec2(sx, mainWP.y + 7.0f),
                        ImVec2(sx + 70.0f, mainWP.y + 7.0f),
                        IM_COL32(45, 180, 255, 235),
                        2.0f
                    );

                    
                    const ImVec2 hMin(
                        mainWP.x + 12.0f,
                        mainWP.y + 11.0f
                    );
                    const ImVec2 hMax(
                        mainWP.x + mainWS.x - 12.0f,
                        mainWP.y + 11.0f + headerHeight
                    );

                    mainDL->AddRectFilled(
                        hMin, hMax,
                        IM_COL32(4, 18, 42, 235),
                        5.0f
                    );

                    mainDL->AddRect(
                        hMin, hMax,
                        IM_COL32(0, 100, 200, 220),
                        5.0f, 0, 1.0f
                    );

                    static const char* brand = "NULL-BYTE";
                    static ImVec2 brandSize = ImVec2(-1.0f, 0.0f);
                    if (brandSize.x < 0.0f) brandSize = ImGui::CalcTextSize(brand);

                    mainDL->AddText(
                        ImVec2(
                            mainWP.x +
                                (mainWS.x - brandSize.x) * 0.5f,
                            hMin.y +
                                (headerHeight - brandSize.y) * 0.5f
                        ),
                        IM_COL32(25, 180, 255, 255),
                        brand
                    );

                    mainDL->AddText(
                        ImVec2(
                            hMin.x + 10.0f,
                            hMin.y + 12.0f
                        ),
                        IM_COL32(255, 195, 30, 255),
                        "////"
                    );

                    mainDL->AddText(
                        ImVec2(
                            hMax.x - 54.0f,
                            hMin.y + 12.0f
                        ),
                        IM_COL32(80, 170, 255, 255),
                        "///"
                    );

                    
                    ImGui::SetCursorScreenPos(
                        ImVec2(
                            hMin.x + 70.0f,
                            hMin.y + 3.0f
                        )
                    );

                    ImGui::InvisibleButton(
                        "##NULL-BYTE_MainDrag",
                        ImVec2(
                            (hMax.x - hMin.x) - 140.0f,
                            headerHeight - 6.0f
                        )
                    );

                    if (ImGui::IsItemActive() &&
                        ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
                        if (!mainDragging) {
                            const ImVec2 mp = ImGui::GetMousePos();
                            mainDragging = true;
                            mainDragOffset = ImVec2(
                                mp.x - mainPos.x,
                                mp.y - mainPos.y
                            );
                        }

                        const ImVec2 mp = ImGui::GetMousePos();
                        mainPos = ImVec2(
                            mp.x - mainDragOffset.x,
                            mp.y - mainDragOffset.y
                        );
                    }

                    if (!ImGui::IsMouseDown(ImGuiMouseButton_Left))
                        mainDragging = false;

                    ImGui::SetCursorPos(ImVec2(10.0f, 61.0f));

                    
                    
                    ImGui::PushStyleColor(
                        ImGuiCol_ChildBg,
                        ImVec4(0.008f, 0.003f, 0.012f, 0.99f)
                    );
                    ImGui::PushStyleVar(
                        ImGuiStyleVar_ChildRounding,
                        5.0f
                    );

                    ImGui::BeginChild(
                        "MainContent",
                        ImVec2(
                            mainWS.x - 20.0f,
                            mainWS.y - 71.0f
                        ),
                        true,
                        ImGuiWindowFlags_AlwaysVerticalScrollbar
                    );

                    if (tab == 1) {
    const float totalWidth = ImGui::GetContentRegionAvail().x;
    const float totalHeight = ImGui::GetContentRegionAvail().y;
    const float spacing = 8.0f;
    const float panelWidth = (totalWidth - spacing) * 0.5f;
    const float panelHeight = (totalHeight - spacing) * 0.5f;
    const float rightColumnHeight = (totalHeight - spacing);
    const float changelogHeight = rightColumnHeight * 0.70f;
    const float creditsHeight = rightColumnHeight - changelogHeight - spacing;

    float infoTimer = (float)ImGui::GetTime();
    ImVec4 rgbColor = ImVec4((sin(infoTimer) * 0.5f + 0.5f), (sin(infoTimer + 2.0f) * 0.5f + 0.5f), (sin(infoTimer + 4.0f) * 0.5f + 0.5f), 1.0f);

    static char model[64] = "Unknown";
    static char osVer[16] = "Unknown";
    static char ramStr[32] = "0.0GB / 0.0GB";
    static float batteryTemp = 0.0f;
    GetDeviceData(model, osVer, ramStr, &batteryTemp);

    ImGui::BeginGroup();
    {
        ImGui::BeginChild("InfoPanel", ImVec2(panelWidth, panelHeight), true, ImGuiWindowFlags_NoScrollbar);
        {
            ImGui::TextColored(rgbColor, "Information");
            ImGui::Separator();
            ImGui::Spacing();
            ImGui::TextDisabled("Mod Type :"); ImGui::SameLine(); 
            ImGui::TextColored(ImVec4(0.08f, 0.65f, 1.0f, 1.0f), "Null-Byte External");
            ImGui::TextDisabled("Key Type :"); ImGui::SameLine(); 
            ImGui::TextColored(ImVec4(0.4f, 1.0f, 0.4f, 1.0f), "Premium Quality");
            ImGui::TextDisabled("Game Count :"); ImGui::SameLine();
            ImGui::TextColored(ImVec4(1.0f, 1.0f, 1.0f, 1.0f), "%d", g_TotalMatches);
            if (isLogin) {
                static std::string displayKey = loadKeyFromFile();
                ImGui::TextDisabled("Key :"); ImGui::SameLine(); 
                ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.8f, 1.0f), "%s", displayKey.empty() ? "N/A" : displayKey.c_str());
                static std::string formattedDate = "Loading...";
                static std::string lastFormattedEXP = "";
                if (lastFormattedEXP != EXP && !EXP.empty()) {
                    struct tm tm_exp = {};
                    if (strptime(EXP.c_str(), "%Y-%m-%d", &tm_exp)) {
                        char buffer[64];
                        strftime(buffer, sizeof(buffer), "%b %d, %Y", &tm_exp);
                        formattedDate = buffer;
                    } else {
                        formattedDate = EXP;
                    }
                    lastFormattedEXP = EXP;
                }
                ImGui::TextDisabled("Expiry :"); ImGui::SameLine(); 
                ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.0f, 1.0f), "%s", formattedDate.c_str());
            }
        }
        ImGui::EndChild();

        ImGui::BeginChild("DevicePanel", ImVec2(panelWidth, panelHeight), true, ImGuiWindowFlags_NoScrollbar);
        {
            ImGui::TextColored(rgbColor, "Device Information");
            ImGui::Separator();
            ImGui::Spacing();

            char osDisplay[32];
            snprintf(osDisplay, sizeof(osDisplay), "Android %s", osVer);

            float currentRamVal = 0.0f;
            float totalRamVal = 0.0f;
            sscanf(ramStr, "%fGB / %fGB", &currentRamVal, &totalRamVal);

            float ramUsagePercent = (totalRamVal > 0) ? (currentRamVal / totalRamVal) * 100.0f : 0.0f;
            ImVec4 ramColor = (ramUsagePercent > 90.0f) ? ImVec4(1.0f, 0.4f, 0.4f, 1.0f) : (ramUsagePercent > 70.0f ? ImVec4(1.0f, 0.8f, 0.0f, 1.0f) : ImVec4(0.4f, 1.0f, 0.4f, 1.0f));
            ImVec4 tempColor = (batteryTemp > 45.0f) ? ImVec4(1.0f, 0.4f, 0.4f, 1.0f) : (batteryTemp > 40.0f ? ImVec4(1.0f, 0.8f, 0.0f, 1.0f) : ImVec4(0.4f, 1.0f, 0.4f, 1.0f));

            auto DrawRow = [&](const char* label, const char* value) {
                ImGui::TextDisabled("%s", label); 
                ImGui::SameLine(); 
                ImGui::Text("%s", value);
            };

            DrawRow("Model :", model);
            DrawRow("OS Version :", osDisplay);
            
            ImGui::TextDisabled("Memory Usage :"); ImGui::SameLine();
            ImGui::TextColored(ramColor, "%s", ramStr);

            ImGui::TextDisabled("Temperature :"); ImGui::SameLine();
            ImGui::TextColored(tempColor, "%.1f C", batteryTemp);

            DrawRow("Platform :", "arm64-v8a");
        }
        ImGui::EndChild();
    }
    ImGui::EndGroup();

    ImGui::SameLine();

    ImGui::BeginGroup();
    {
        ImGui::BeginChild("ChangelogPanel", ImVec2(panelWidth, changelogHeight > 60.0f ? changelogHeight : 60.0f), true, ImGuiWindowFlags_AlwaysVerticalScrollbar);
        {
            ImGui::TextColored(rgbColor, "Changelogs");
            ImGui::Separator();
            ImGui::Spacing();

            auto BulletText = [](const char* text) {
                ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 4.0f);
                ImGui::TextWrapped("* %s", text);
            };

            ImGui::Separator();
            ImGui::Spacing();
            ImGui::TextColored(ImVec4(0.3f, 0.6f, 1.0f, 1.0f), ICON_FA_LOCK " [v1.6.57] Security & Integrity");
            BulletText("Replaced single-flag integrity check with 4-guard state machine");
            BulletText("Fixed false logout caused by background integrity thread");
            BulletText("Improved StrGuard with layered byte transformation");
            BulletText("Raised tamper detection threshold to prevent false positives");
            BulletText("Periodic check now requires 8+ consecutive library failures");
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();
            ImGui::TextColored(ImVec4(0.3f, 1.0f, 0.4f, 1.0f), ICON_FA_STAR " [v1.6.57] Features");
            BulletText("Pricelist UI improved with better spacing and layout");
            BulletText("Changelog now shows all entries with proper scrolling");
            BulletText("Added Camo Override support (Off / Diamond / Red Sprite)");
            BulletText("Added One-Click Best Skin for all weapons");
            BulletText("Added Auto Apply Best Skin on Load toggle");
            BulletText("Added Stream Hide mode via EGL separation");
            BulletText("Snowboard skin selector with favorites system");
            BulletText("Virtual keyboard for skin search on mobile");
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();
            ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), ICON_FA_WRENCH " [v1.6.57] Fixes & Optimization");
            BulletText("Fixed ESP Count display");
            BulletText("Fixed Aimbot slider range");
            BulletText("Fixed menu on Android 16 devices");
            BulletText("Reduced per-frame allocations in render loop");
            BulletText("Cached static device info to avoid repeated system calls");
            BulletText("Telegram reporter: fixed race on rate limiter with CAS");
            BulletText("Config save/load preserves all ESP color fields");
            BulletText("Removed redundant curl RTLD_NOLOAD that silently failed");
        }
        ImGui::EndChild();

        ImGui::BeginChild("CreditsPanel", ImVec2(panelWidth, creditsHeight > 40.0f ? creditsHeight : 40.0f), true, ImGuiWindowFlags_NoScrollbar);
        {
            ImGui::Spacing();
            ImGui::TextColored(ImVec4(0.55f, 0.55f, 0.55f, 1.0f), "About");
            ImGui::Separator();
            ImGui::Spacing();
            
            float availH = ImGui::GetContentRegionAvail().y;
            float imageSize = std::min(availH - 10.0f, 48.0f); 
            if (imageSize < 16.0f) imageSize = 16.0f;

            ImGui::BeginGroup();
            {
                if (LogoGarena.textureId != 0) {
                    ImGui::Image(LogoGarena.textureId, ImVec2(imageSize, imageSize));
                    ImGui::SameLine(0, 12.0f);
                }

                ImGui::BeginGroup();
                {
                    ImGui::TextDisabled("Version");
                    ImGui::SameLine(0, 4.0f);
                    ImGui::Text(":");
                    ImGui::SameLine(0, 4.0f);
                    ImGui::TextColored(ImVec4(0.2f, 0.9f, 0.2f, 1.0f), "1.6.57");

                    ImGui::TextDisabled("Developer");
                    ImGui::SameLine(0, 4.0f);
                    ImGui::Text(":");
                    ImGui::SameLine(0, 4.0f);
                    ImGui::TextColored(ImVec4(0.2f, 0.9f, 0.2f, 1.0f), "@qqxaii");
                }
                ImGui::EndGroup();
            }
            ImGui::EndGroup();
        }
        ImGui::EndChild();
    }
    ImGui::EndGroup();
}

if (tab == 2) {
    const float totalWidth = ImGui::GetContentRegionAvail().x;
    const float spacing = 10.0f;
    const float panelWidth = (totalWidth - spacing) * 0.5f; 
    const float childHeight = ImGui::GetContentRegionAvail().y;

    float rgb_timer = (float)ImGui::GetTime();
    ImVec4 rgb_color = ImVec4((sin(rgb_timer) * 0.5f + 0.5f), (sin(rgb_timer + 2.0f) * 0.5f + 0.5f), (sin(rgb_timer + 4.0f) * 0.5f + 0.5f), 1.0f);
    
    ImGui::BeginGroup();
    ImGui::BeginChild("ESP Nav##1", ImVec2(panelWidth, (childHeight * 0.64f) - (spacing / 2)), true);
    
    ImGui::TextColored(rgb_color, "Visual Features");
    ImGui::Separator();
    ImGui::Spacing();
    
    RenderStyledToggle("Show Line", &Config.ESPMenu.isPlayerLine);
    RenderStyledToggle("Show Box", &Config.ESPMenu.Box);
    RenderStyledToggle("Show Health", &Config.ESPMenu.Health);
    RenderStyledToggle("Show Name", &Config.ESPMenu.Name);
    RenderStyledToggle("Show Distance", &Config.ESPMenu.Distance);
    RenderStyledToggle("Show Counter", &Config.ESPMenu.Count);
    RenderStyledToggle("Show Alert", &Config.ESPMenu.Alert);
    RenderStyledToggle("Show Skeleton", &Config.ESPMenu.Skeleton);
    
    ImGui::EndChild();
    ImGui::EndGroup();

    ImGui::SameLine(0, spacing);

    ImGui::BeginGroup();
    ImGui::BeginChild("ESP Preview Child", ImVec2(panelWidth, (childHeight * 0.64f) - (spacing / 2)), true, ImGuiWindowFlags_NoScrollbar);
    
    ImGui::TextColored(rgb_color, "Visual Preview");
    ImGui::Separator();
    ImGui::Spacing();
    
    ImDrawList* draw = ImGui::GetWindowDrawList();
    ImVec2 pMin = ImGui::GetCursorScreenPos();
    ImVec2 pMax = ImVec2(ImGui::GetWindowPos().x + ImGui::GetWindowWidth() - 10.0f, ImGui::GetWindowPos().y + ImGui::GetWindowHeight() - 10.0f);
    
    ImGui::Dummy(ImVec2(pMax.x - pMin.x, pMax.y - pMin.y));

    if (pMax.x > pMin.x && pMax.y > pMin.y) {
        draw->PushClipRect(pMin, pMax, true);
        
        static float target_switch_timer = 0.0f;
        static bool preview_is_bot = false;
        target_switch_timer += ImGui::GetIO().DeltaTime;
        if (target_switch_timer >= 3.0f) {
            preview_is_bot = !preview_is_bot;
            target_switch_timer = 0.0f;
        }

        ImU32 color = preview_is_bot ? 
            ImGui::ColorConvertFloat4ToU32(ImVec4(Config.sColorsESPBOT.LineBOT[0], Config.sColorsESPBOT.LineBOT[1], Config.sColorsESPBOT.LineBOT[2], 1.0f)) :
            ImGui::ColorConvertFloat4ToU32(ImVec4(Config.sColorsESPPLAYER.LinePLAYER[0], Config.sColorsESPPLAYER.LinePLAYER[1], Config.sColorsESPPLAYER.LinePLAYER[2], 1.0f));
        
        ImU32 boxColor = preview_is_bot ? 
            ImGui::ColorConvertFloat4ToU32(ImVec4(Config.sColorsESPBOT.BoxBOT[0], Config.sColorsESPBOT.BoxBOT[1], Config.sColorsESPBOT.BoxBOT[2], 1.0f)) :
            ImGui::ColorConvertFloat4ToU32(ImVec4(Config.sColorsESPPLAYER.BoxPLAYER[0], Config.sColorsESPPLAYER.BoxPLAYER[1], Config.sColorsESPPLAYER.BoxPLAYER[2], 1.0f));
        
        float bThick = preview_is_bot ? Config.Bbox : Config.Pbox;
        float sThick = 1.5f; 

        float previewWidth = pMax.x - pMin.x;
        float previewHeight = pMax.y - pMin.y;
        
        static float movement_timer = 0.0f;
        movement_timer += ImGui::GetIO().DeltaTime * 3.8f; 
        float xOffset = sin(movement_timer * 0.4f) * (previewWidth * 0.18f); 

        ImVec2 center = ImVec2((pMin.x + previewWidth * 0.5f) + xOffset, pMin.y + previewHeight * 0.5f + 20.0f);
        
        float bH = previewHeight * 0.65f; 
        float bW = bH * 0.45f;
        float x = center.x - (bW / 2);
        float y = center.y - (bH / 2);

        ImVec2 HeadSc = ImVec2(center.x, y);

        if (Config.ESPMenu.Skeleton) {
            ImVec2 head = ImVec2(center.x, y + (bH * 0.12f));
            ImVec2 neck = ImVec2(center.x, y + (bH * 0.22f));
            ImVec2 spine = ImVec2(center.x, y + (bH * 0.42f));
            ImVec2 hips = ImVec2(center.x, y + (bH * 0.62f));

            draw->AddCircle(head, bH * 0.055f, color, 12, sThick);
            draw->AddLine(head, neck, color, sThick);
            draw->AddLine(neck, spine, color, sThick);
            draw->AddLine(spine, hips, color, sThick);

            float legSwingLeft = sin(movement_timer);
            float legSwingRight = -sin(movement_timer);
            
            float leftKneeX = center.x - (bW * 0.14f) + (legSwingLeft * (bW * 0.12f));
            float leftKneeY = y + (bH * 0.76f) - (fabs(legSwingLeft) * (bH * 0.03f));
            ImVec2 leftKnee = ImVec2(leftKneeX, leftKneeY);
            ImVec2 leftFoot = ImVec2(center.x - (bW * 0.18f) + (legSwingLeft * (bW * 0.28f)), y + (bH * 0.95f));
            
            draw->AddLine(hips, leftKnee, color, sThick);
            draw->AddLine(leftKnee, leftFoot, color, sThick);

            float rightKneeX = center.x + (bW * 0.14f) + (legSwingRight * (bW * 0.12f));
            float rightKneeY = y + (bH * 0.76f) - (fabs(legSwingRight) * (bH * 0.03f));
            ImVec2 rightKnee = ImVec2(rightKneeX, rightKneeY);
            ImVec2 rightFoot = ImVec2(center.x + (bW * 0.18f) + (legSwingRight * (bW * 0.28f)), y + (bH * 0.95f));
            
            draw->AddLine(hips, rightKnee, color, sThick);
            draw->AddLine(rightKnee, rightFoot, color, sThick);

            float armSwingLeft = -sin(movement_timer);
            float armSwingRight = sin(movement_timer);

            ImVec2 leftElbow = ImVec2(center.x - (bW * 0.22f) + (armSwingLeft * (bW * 0.10f)), y + (bH * 0.38f));
            ImVec2 leftHand = ImVec2(center.x - (bW * 0.32f) + (armSwingLeft * (bW * 0.22f)), y + (bH * 0.52f));
            draw->AddLine(neck, leftElbow, color, sThick);
            draw->AddLine(leftElbow, leftHand, color, sThick);

            ImVec2 rightElbow = ImVec2(center.x + (bW * 0.22f) + (armSwingRight * (bW * 0.10f)), y + (bH * 0.38f));
            ImVec2 rightHand = ImVec2(center.x + (bW * 0.32f) + (armSwingRight * (bW * 0.22f)), y + (bH * 0.52f));
            draw->AddLine(neck, rightElbow, color, sThick);
            draw->AddLine(rightElbow, rightHand, color, sThick);
        }

        if (Config.ESPMenu.Box) {
            float lW = bW * 0.25f; float lH = bH * 0.2f;
            ImVec2 corners[8][2] = {
                {{x, y}, {x + lW, y}}, {{x, y}, {x, y + lH}},
                {{x + bW, y}, {x + bW - lW, y}}, {{x + bW, y}, {x + bW, y + lH}},
                {{x, y + bH}, {x + lW, y + bH}}, {{x, y + bH}, {x, y + bH - lH}},
                {{x + bW, y + bH}, {x + bW - lW, y + bH}}, {{x + bW, y + bH}, {x + bW, y + bH - lH}}
            };
            for (auto& edge : corners) {
                draw->AddLine(edge[0], edge[1], IM_COL32(0, 0, 0, 255), bThick + 1.5f);
                draw->AddLine(edge[0], edge[1], boxColor, bThick);
            }
        }

        if (Config.ESPMenu.Name || Config.ESPMenu.Distance || Config.ESPMenu.Health) {
            const char* dTxt = "35m";
            std::string nameTxt = preview_is_bot ? "Bot" : "Player";
            
            float padding = 8.0f;
            float iconSpace = (Config.ESPMenu.Name || Config.ESPMenu.Distance) ? 28.0f : 0.0f;
            ImVec2 nameSize = Config.ESPMenu.Name ? ImGui::CalcTextSize(nameTxt.c_str()) : ImVec2(0,0);
            ImVec2 distSize = Config.ESPMenu.Distance ? ImGui::CalcTextSize(dTxt) : ImVec2(0,0);
            
            float boxW = (Config.ESPMenu.Name || Config.ESPMenu.Distance) ? (iconSpace + nameSize.x + distSize.x + (padding * 4)) : 65.0f;
            float boxH = (Config.ESPMenu.Name || Config.ESPMenu.Distance) ? 42.0f : 15.0f;
            float boxX = HeadSc.x - (boxW / 2.0f); 
            float boxY = y - boxH - 16.0f; 

            draw->AddRectFilled(ImVec2(boxX, boxY), ImVec2(boxX + boxW, boxY + boxH), IM_COL32(15, 15, 15, 220), 6.0f);
            draw->AddRect(ImVec2(boxX, boxY), ImVec2(boxX + boxW, boxY + boxH), IM_COL32(120, 120, 120, 255), 6.0f, 0, 1.5f);

            float currentX = boxX + padding;
            if (Config.ESPMenu.Name || Config.ESPMenu.Distance) {
                float iX = currentX + 10.0f; float iY = boxY + 16.0f;
                if (preview_is_bot) {
                    draw->AddLine(ImVec2(iX - 4, iY - 7), ImVec2(iX - 2, iY - 4), color, 1.2f);
                    draw->AddLine(ImVec2(iX + 4, iY - 7), ImVec2(iX + 2, iY - 4), color, 1.2f);
                    draw->AddRectFilled(ImVec2(iX - 6, iY - 4), ImVec2(iX + 6, iY + 4), color, 1.5f);
                    draw->AddCircleFilled(ImVec2(iX - 2.5f, iY - 1), 1.2f, IM_COL32(15, 15, 15, 255));
                    draw->AddCircleFilled(ImVec2(iX + 2.5f, iY - 1), 1.2f, IM_COL32(15, 15, 15, 255));
                } else {
                    draw->AddCircleFilled(ImVec2(iX, iY - 8), 1.5f, color);
                    draw->AddCircleFilled(ImVec2(iX, iY - 3), 4.5f, color);
                    draw->AddRectFilled(ImVec2(iX - 6, iY + 3), ImVec2(iX + 6, iY + 8), color, 10.0f, ImDrawFlags_RoundCornersTop);
                }
                currentX += iconSpace;
            }
            
            if (Config.ESPMenu.Name) { 
                draw->AddText(nullptr, 17.0f, ImVec2(currentX, boxY + 6), color, nameTxt.c_str()); 
                currentX += nameSize.x + padding; 
            }
            if (Config.ESPMenu.Distance) {
                draw->AddText(nullptr, 15.0f, ImVec2(currentX, boxY + 8), IM_COL32(220, 220, 220, 255), dTxt);
            }
            if (Config.ESPMenu.Health) {
                float barY = boxY + boxH - 10.0f; 
                float barW = boxW - (padding * 2); 
                float hpW = (barW * 85) / 100.0f; 
                long hCol = IM_COL32(76, 255, 0, 255); 
                draw->AddRectFilled(ImVec2(boxX + padding, barY), ImVec2(boxX + padding + barW, barY + 5), IM_COL32(40, 40, 40, 255), 2.0f);
                draw->AddRectFilled(ImVec2(boxX + padding, barY), ImVec2(boxX + padding + hpW, barY + 5), hCol, 2.0f);
            }
        }

        draw->PopClipRect();
    }
    
    ImGui::EndChild();
    ImGui::EndGroup();

    ImGui::Spacing();

    ImGui::BeginChild("ESP Config Panel", ImVec2(totalWidth, (childHeight * 0.36f) - (spacing / 2)), true, ImGuiWindowFlags_AlwaysVerticalScrollbar);
    
    ImGui::TextColored(rgb_color, "Visual Configuration");
    ImGui::Separator();
    ImGui::Spacing();

    const float sliderWidth = 160.0f; 
    const float alignX = ImGui::GetContentRegionAvail().x - sliderWidth - 5.0f;

    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(3, 2));

    ImGui::ColorEdit3("Bot Line", Config.sColorsESPBOT.LineBOT, ImGuiColorEditFlags_NoInputs);
    ImGui::SameLine(alignX);
    ImGui::PushItemWidth(sliderWidth);
    RenderStyledSlider("##BlineSlider", &Config.Bline, 0.5f, 10.0f);
    ImGui::PopItemWidth();

    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 1.0f);

    ImGui::ColorEdit3("Bot Box", Config.sColorsESPBOT.BoxBOT, ImGuiColorEditFlags_NoInputs);
    ImGui::SameLine(alignX);
    ImGui::PushItemWidth(sliderWidth);
    RenderStyledSlider("##BboxSlider", &Config.Bbox, 0.5f, 10.0f);
    ImGui::PopItemWidth();

    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 1.0f);

    ImGui::ColorEdit3("Player Line", Config.sColorsESPPLAYER.LinePLAYER, ImGuiColorEditFlags_NoInputs);
    ImGui::SameLine(alignX);
    ImGui::PushItemWidth(sliderWidth);
    RenderStyledSlider("##PlineSlider", &Config.Pline, 0.5f, 5.0f);
    ImGui::PopItemWidth();

    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 1.0f);

    ImGui::ColorEdit3("Player Box", Config.sColorsESPPLAYER.BoxPLAYER, ImGuiColorEditFlags_NoInputs);
    ImGui::SameLine(alignX);
    ImGui::PushItemWidth(sliderWidth);
    RenderStyledSlider("##PboxSlider", &Config.Pbox, 0.5f, 5.0f);
    ImGui::PopItemWidth();

    ImGui::PopStyleVar();
    ImGui::EndChild();
}
        
if (tab == 3) {
    const float totalWidth = ImGui::GetContentRegionAvail().x;
    const float spacing = 10.0f;
    const float panelWidth = (totalWidth - spacing) * 0.5f; 
    const float childHeight = ImGui::GetContentRegionAvail().y;
    
    float rgb_timer = (float)ImGui::GetTime();
    ImVec4 rgb_color = ImVec4(
        (sin(rgb_timer) * 0.5f + 0.5f),
        (sin(rgb_timer + 2.0f) * 0.5f + 0.5f),
        (sin(rgb_timer + 4.0f) * 0.5f + 0.5f),
        1.0f
    );

    ImGui::BeginGroup();
    {
        ImGui::BeginChild("Memory Nav##2", ImVec2(panelWidth, (childHeight * 0.50f) - (spacing / 2)), true);
        {
            ImGui::TextColored(rgb_color, "Aim Navigation");
            ImGui::Separator();
            ImGui::Spacing();
            
            RenderStyledToggle("Aimlock", &Config.Aim.AimAssist);
            RenderStyledToggle("Aimbot 360", &Config.Aim.Aimbot360);
            RenderStyledToggle("Render FOV", &Config.ESPMenu.Crosshair);
            RenderStyledToggle("Render AimLine", &Config.ESPMenu.Aimline);
        }
        ImGui::EndChild();

        ImGui::BeginChild("Weapon Memory Child", ImVec2(panelWidth, (childHeight * 0.50f) - (spacing / 2)), true, ImGuiWindowFlags_NoScrollbar);
        {
            ImGui::TextColored(rgb_color, "Weapon Memory");
            ImGui::Separator();
            ImGui::Spacing();
            
            RenderStyledToggle("Bullet Track", &Config.Aim.BulletTrack);
            RenderStyledToggle("Hitbox", &Config.ExtraMenu.Hit);
            RenderStyledToggle("No Overheat", &Config.ExtraMenu.Rpd);
            RenderStyledToggle("Long Range", &Config.ExtraMenu.Range);
            RenderStyledToggle("Instant Shot", &Config.ExtraMenu.AutoSnipe);
            RenderStyledToggle("Quick Firing", &Config.ExtraMenu.Auto);
            RenderStyledToggle("Weapon Kinetic", &Config.ExtraMenu.Kinetic);
        }
        ImGui::EndChild();
    }
    ImGui::EndGroup();

    ImGui::SameLine(0, spacing);

    ImGui::BeginGroup();
    {
        ImGui::BeginChild("Aim Settings Child##3", ImVec2(panelWidth, (childHeight * 0.50f) - (spacing / 2)), true);
        {
            ImGui::TextColored(rgb_color, "Aim Settings");
            ImGui::Separator();
            ImGui::Spacing();
            
            
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.8f, 0.8f, 0.8f, 1.0f));
            ImGui::Text("Aim Assist");
            ImGui::PopStyleColor();
            ImGui::SameLine(ImGui::GetContentRegionAvail().x - 30.0f);
            ImGui::SetWindowFontScale(0.85f);
            ImGui::TextDisabled("%.0f%%", Config.Aim.AimAssistSize);
            ImGui::SetWindowFontScale(1.0f);
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 5.0f);
            RenderStyledSlider("##AimlockAdj", &Config.Aim.AimAssistSize, 0.0f, 100.0f);
            ImGui::Spacing();
            

            
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.8f, 0.8f, 0.8f, 1.0f));
            ImGui::Text("FOV Size");
            ImGui::PopStyleColor();
            ImGui::SameLine(ImGui::GetContentRegionAvail().x - 30.0f);
            ImGui::SetWindowFontScale(0.85f);
            ImGui::TextDisabled("%.0f%%", (Config.Aim.size / 500.0f) * 100.0f);
            ImGui::SetWindowFontScale(1.0f);
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 5.0f);
            RenderStyledSlider("##FOVScaleSlider", &Config.Aim.size, 0.0f, 500.0f);
            ImGui::Spacing();
            
        }
        ImGui::EndChild();

        ImGui::BeginChild("Memory Content##2", ImVec2(panelWidth, (childHeight * 0.50f) - (spacing / 2)), true, ImGuiWindowFlags_NoScrollbar);
        {
            ImGui::TextColored(rgb_color, "Weapon Enhancer");
            ImGui::Separator();
            ImGui::Spacing();
            
            RenderStyledToggle("No Recoil", &Config.ExtraMenu.Recoil);
            RenderStyledToggle("No Spread", &Config.ExtraMenu.Spread);
            RenderStyledToggle("No Reload", &Config.ExtraMenu.Reload);
            RenderStyledToggle("No Scope", &Config.ExtraMenu.Scope);
            RenderStyledToggle("No Switch", &Config.ExtraMenu.Switch);
            RenderStyledToggle("No Shake", &Config.ExtraMenu.Shake);
            RenderStyledToggle("No Flashbang", &Config.ExtraMenu.Flash);
        }
        ImGui::EndChild();
    }
    ImGui::EndGroup();
}

if (tab == 4) {
    const float totalWidth = ImGui::GetContentRegionAvail().x;
    const float spacing = 10.0f;
    const float panelWidth = (totalWidth - spacing) * 0.5f; 
    const float childHeight = ImGui::GetContentRegionAvail().y;

    float rgb_timer = (float)ImGui::GetTime();
    ImVec4 rgb_color = ImVec4(
        (sin(rgb_timer) * 0.5f + 0.5f),
        (sin(rgb_timer + 2.0f) * 0.5f + 0.5f),
        (sin(rgb_timer + 4.0f) * 0.5f + 0.5f),
        1.0f
    );

    ImGui::BeginGroup();
    {
        ImGui::BeginChild("Ability Nav##3", ImVec2(panelWidth, (childHeight * 0.55f) - (spacing / 2)), true);
        {
            ImGui::TextColored(rgb_color, "Movement Abilities");
            ImGui::Separator();
            ImGui::Spacing();

            RenderStyledToggle("Snowboard Boost", &SnowB);
            RenderStyledToggle("Long Slide", &SlideTackle);
            RenderStyledToggle("Speed Hack", &isSpeedHackEnabled);
            RenderStyledToggle("High Jump", &isJumpAdjustmentEnabled);
            if (!isJumpAdjustmentEnabled) {
                jumpHeightMultiplier = 1.0f;
            }
        }
        ImGui::EndChild();

        ImGui::BeginChild("Visual Abilities Child", ImVec2(panelWidth, (childHeight * 0.45f) - (spacing / 2)), true);
        {
            ImGui::TextColored(rgb_color, "Visual Abilities");
            ImGui::Separator();
            ImGui::Spacing();

            RenderStyledToggle("Wallhack Y/B", &Config.ExtraMenu.WallHack);
            RenderStyledToggle("Red Wallhack", &Config.ExtraMenu.RedWallhack);
            RenderStyledToggle("Wallhack Outline", &Config.ExtraMenu.Outline);
        }
        ImGui::EndChild();
    }
    ImGui::EndGroup();

    ImGui::SameLine(0, spacing);

    ImGui::BeginGroup();
    {
        ImGui::BeginChild("Ability Content##3", ImVec2(panelWidth, (childHeight * 0.55f) - (spacing / 2)), true);
        {
            ImGui::TextColored(rgb_color, "Ability Settings");
            ImGui::Separator();
            ImGui::Spacing();

            
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.8f, 0.8f, 0.8f, 1.0f));
            ImGui::Text("Snowboard Settings");
            ImGui::PopStyleColor();
            ImGui::SameLine(ImGui::GetContentRegionAvail().x - 30.0f);
            ImGui::SetWindowFontScale(0.85f);
            ImGui::TextDisabled("%.0f%%", SnowBsize);
            ImGui::SetWindowFontScale(1.0f);
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 5.0f);
            RenderStyledSlider("##SnowBoost", &SnowBsize, 0.0f, 100.0f);
            ImGui::Spacing();
            

            
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.8f, 0.8f, 0.8f, 1.0f));
            ImGui::Text("Slide Settings");
            ImGui::PopStyleColor();
            ImGui::SameLine(ImGui::GetContentRegionAvail().x - 30.0f);
            ImGui::SetWindowFontScale(0.85f);
            ImGui::TextDisabled("%.0f%%", (SlideRange / 30.0f) * 100.0f);
            ImGui::SetWindowFontScale(1.0f);
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 5.0f);
            RenderStyledSlider("##SlideRange", &SlideRange, 0.0f, 30.0f);
            ImGui::Spacing();
            

            
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.8f, 0.8f, 0.8f, 1.0f));
            ImGui::Text("Speed Settings");
            ImGui::PopStyleColor();
            ImGui::SameLine(ImGui::GetContentRegionAvail().x - 30.0f);
            ImGui::SetWindowFontScale(0.85f);
            ImGui::TextDisabled("%.0f%%", ((speedHackMultiplier - 0.5f) / 9.5f) * 100.0f);
            ImGui::SetWindowFontScale(1.0f);
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 5.0f);
            RenderStyledSlider("##SpeedHack", &speedHackMultiplier, 0.5f, 10.0f);
            ImGui::Spacing();
            

            
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.8f, 0.8f, 0.8f, 1.0f));
            ImGui::Text("Jump Settings");
            ImGui::PopStyleColor();
            ImGui::SameLine(ImGui::GetContentRegionAvail().x - 30.0f);
            ImGui::SetWindowFontScale(0.85f);
            ImGui::TextDisabled("%.0f%%", ((jumpHeightMultiplier - 0.5f) / 4.5f) * 100.0f);
            ImGui::SetWindowFontScale(1.0f);
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 5.0f);
            RenderStyledSlider("##JumpHeight", &jumpHeightMultiplier, 0.5f, 5.0f);
            ImGui::Spacing();
            
        }
        ImGui::EndChild();

        ImGui::BeginChild("Additional Features Child", ImVec2(panelWidth, (childHeight * 0.45f) - (spacing / 2)), true);
        {
            ImGui::TextColored(rgb_color, "Additional Features");
            ImGui::Separator();
            ImGui::Spacing();

            RenderStyledToggle("No Parachute", &Config.ExtraMenu.Parachute);
            RenderStyledToggle("Sky Diving Speed", &Config.ExtraMenu.Diving);

        }
        ImGui::EndChild();
    }
    ImGui::EndGroup();
}

static float scrollVelocity = 0.0f;
static float friction = 0.95f;
static char charSearchQuery[256] = "";

static std::unordered_map<int, uintptr_t> cachedCharacterModels;
static std::unordered_map<int, uintptr_t> cachedItemResources;
static std::unordered_map<int, uintptr_t> cachedRoleConfs;
static std::unordered_map<int, uintptr_t> cachedWeaponConfs;
static std::unordered_map<int, uintptr_t> cachedWeaponExtras;
static uintptr_t cachedDeadboxSkin = 0;
static uintptr_t cachedPlaneSkin = 0;

if (tab == 5) {    
    ImGui::SetWindowFontScale(1.0f);
    
    float fullWidth = ImGui::GetContentRegionAvail().x;
    float childHeight = ImGui::GetContentRegionAvail().y;

    ImGui::BeginChild("##SkinPanelFull", ImVec2(fullWidth, childHeight), true, ImGuiWindowFlags_NoScrollbar);
    
    float time = (float)ImGui::GetTime();
    float pulse = (sinf(time * 3.0f) * 0.5f) + 0.5f; 
    ImVec4 activeColor = ImVec4(0.0f, 0.7f + (pulse * 0.3f), 1.0f, 1.0f);

    ImGui::Spacing();
    static int skin_tab = 0;
    const char* tab_names[] = { "Target", "Chars", "Guns", "Watch", "Box", "Plane", "Vehicle" };
    static std::map<std::string, bool> ui_ToggleStates;

    float availableW = ImGui::GetContentRegionAvail().x;
    float spacingX = ImGui::GetStyle().ItemSpacing.x;
    float tabBtnW = (availableW - (spacingX * 6)) / 7.0f;

    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 10.0f);
    for (int i = 0; i < 7; i++) {
        if (i > 0) ImGui::SameLine();
        bool selected = (skin_tab == i);
        
        if (selected) {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.02f, 0.08f, 0.22f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.02f, 0.08f, 0.22f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.02f, 0.08f, 0.22f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_Text, activeColor);
            ImGui::PushStyleColor(ImGuiCol_Border, activeColor);
            ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.2f);
        } else {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.12f, 0.12f, 0.12f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.5f, 0.5f, 0.5f, 1.0f));
            ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.0f);
        }

        if (ImGui::Button(tab_names[i], ImVec2(tabBtnW, 40))) {
            skin_tab = i;
            scrollVelocity = 0.0f;
        }

        if (selected) {
            ImVec2 p_min = ImGui::GetItemRectMin();
            ImVec2 p_max = ImGui::GetItemRectMax();
            ImGui::GetWindowDrawList()->AddRectFilled(
                ImVec2(p_min.x + 8, p_max.y - 3), 
                ImVec2(p_max.x - 8, p_max.y - 1), 
                ImGui::GetColorU32(activeColor), 2.0f
            );
            ImGui::PopStyleVar();
            ImGui::PopStyleColor(5);
        } else {
            ImGui::PopStyleVar();
            ImGui::PopStyleColor(2);
        }
    }
    ImGui::PopStyleVar();

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    ImGui::TextColored(activeColor, ICON_FA_SEARCH " Search Filters");
    
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 8.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.10f, 0.10f, 0.10f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_Border, activeColor); 
    
    ImGui::PushItemWidth(-1.0f);
    g_SkinSearch.RenderSearchBar();
    
    static bool showKeyboardWindow = false;
    if (ImGui::IsItemActive()) { 
        showKeyboardWindow = true; 
    }
    ImGui::PopItemWidth();
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(2);

    ImGui::Spacing();
    ImGui::Separator();

    int itemCount = 0;
    const char* itemType = "";
    const char* rawSearchQuery = g_SkinSearch.GetSearchQuery();
    std::string searchLower = (rawSearchQuery && rawSearchQuery[0]) ? ToLower(rawSearchQuery) : std::string{};
    switch (skin_tab) {
        case 0: itemCount = g_targetCharacters.size(); itemType = "Target"; break;
        case 1: itemCount = charData.size(); itemType = "Characters"; break;
        case 2: itemCount = itemData.size(); itemType = "Weapons"; break;
        case 3: itemCount = watch.size(); itemType = "Watches"; break;
        case 4: itemCount = deadboxF.size(); itemType = "Deadboxes"; break;
        case 5: itemCount = dropplane.size(); itemType = "Planes"; break;
        case 6: itemCount = snowboardData.size(); itemType = "Vehicles"; break;
    }
    
    ImGui::Spacing();
    ImGui::AlignTextToFramePadding(); 
    ImGui::TextColored(ImVec4(0.05f, 0.65f, 1.0f, 1.0f), "[%s]: %d", itemType, itemCount);
    ImGui::SameLine();
    ImGui::TextDisabled("| Swipe to scroll");
    
    ImGui::SameLine();
    float buttonWidth = 35.0f; 
    ImGui::SetCursorPosX(ImGui::GetWindowWidth() - buttonWidth - ImGui::GetStyle().WindowPadding.x - 5.0f);
    
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 5.0f);
    if (ImGui::Button(ICON_FA_SAVE, ImVec2(buttonWidth, 25))) {
    TriggerSave(); 
    }
    ImGui::PopStyleVar();

    ImGui::Spacing();

    int executeCharIdx = -1;
    int executeWeaponIdx = -1;
    int executeWatchIdx = -1;
    int executeDeadboxIdx = -1;
    int executePlaneIdx = -1;

    int baseID = 0, extraID = 0, skinID = 0, itemID = 0, lootID = 0;

    ImGui::BeginChild("##SkinListScroll", ImVec2(0, childHeight - ImGui::GetCursorPosY() - (showKeyboardWindow ? 40 : 10)), true, ImGuiWindowFlags_NoScrollbar);
        
        if (ImGui::IsWindowHovered()) {
            if (ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
                scrollVelocity = ImGui::GetIO().MouseDelta.y;
                ImGui::SetScrollY(ImGui::GetScrollY() - scrollVelocity);
            } else {
                if (fabsf(scrollVelocity) > 0.1f) {
                    ImGui::SetScrollY(ImGui::GetScrollY() - scrollVelocity);
                    scrollVelocity *= friction;
                } else {
                    scrollVelocity = 0.0f;
                }
            }
        }
        
        ImGuiListClipper clipper;
        std::vector<int> filteredIndices;

        switch (skin_tab) {
        case 0:
            if (!g_targetCharacters.empty()) {
                filteredIndices.clear();
                for (int i = 0; i < (int)g_targetCharacters.size(); i++) {
                    if (!searchLower.empty() && ToLower(g_targetCharacters[i].name).find(searchLower) == std::string::npos) continue;
                    filteredIndices.push_back(i);
                }

                clipper.Begin((int)filteredIndices.size());
                while (clipper.Step()) {
                    for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; i++) {
                        int idx = filteredIndices[i];
                        const auto& target = g_targetCharacters[idx];
                        ImGui::PushID(idx);
                        
                        RenderRarityBadge(target.name.c_str());
                        std::string cleanName = GetCleanName(target.name);

                        bool isSelected = (g_selectedTargetCharIndex == idx);
                        ImVec4 textColor = isSelected ? ImVec4(0.05f, 0.65f, 1.0f, 1.0f) 
                                         : (favorites.count(target.name) ? ImVec4(1.0f, 0.8f, 0.0f, 1.0f) : ImVec4(1.0f, 1.0f, 1.0f, 1.0f));

                        ImGui::PushStyleColor(ImGuiCol_Text, textColor);
                        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8, 8));

                        bool oldState = isSelected;
                        RenderStyledToggle(cleanName.c_str(), &isSelected);

                        if (isSelected != oldState) {
                            float timeNow = (float)ImGui::GetTime();
                            if (timeNow - lastToggleTime[target.name] > 0.5f) toggleCounter[target.name] = 0;
                            toggleCounter[target.name]++;
                            lastToggleTime[target.name] = timeNow;

                            if (toggleCounter[target.name] >= 3) {
                                if (favorites.count(target.name)) favorites.erase(target.name);
                                else favorites.insert(target.name);
                                toggleCounter[target.name] = 0;
                            }

                            if (isSelected) {
                                g_selectedTargetCharIndex = idx;
                            } else if (g_selectedTargetCharIndex == idx) {
                                g_selectedTargetCharIndex = -1;
                            }
                        }

                        ImGui::PopStyleVar();
                        ImGui::PopStyleColor();
                        ImGui::PopID();
                        
                    }
                }
            }
            break;

        case 1:
            if (!charData.empty()) {
                std::vector<int> allIndices(charData.size());
                std::iota(allIndices.begin(), allIndices.end(), 0);
                
                std::sort(allIndices.begin(), allIndices.end(), [&](int a, int b) {
                    bool aFav = favorites.count(charData[a].charName);
                    bool bFav = favorites.count(charData[b].charName);
                    if (aFav != bFav) return aFav > bFav;
                    return a < b;
                });

                filteredIndices.clear();
                for (int idx : allIndices) {
                    if (!searchLower.empty() && ToLower(charData[idx].charName).find(searchLower) == std::string::npos) continue;
                    filteredIndices.push_back(idx);
                }
                
                clipper.Begin((int)filteredIndices.size());
                while (clipper.Step()) {
                    for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; i++) {
                        int idx = filteredIndices[i];
                        const auto& getchar = charData[idx];
                        ImGui::PushID(idx);

                        RenderRarityBadge(getchar.charName.c_str());
                        std::string cleanName = GetCleanName(getchar.charName);

                        ImVec4 textColor = favorites.count(getchar.charName) ? ImVec4(1.0f, 0.8f, 0.0f, 1.0f) : ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
                        ImGui::PushStyleColor(ImGuiCol_Text, textColor);
                        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8, 8));
                        
                        bool isVisualOn = ui_ToggleStates[getchar.charName];
                        bool oldState = isVisualOn;
                        RenderStyledToggle(cleanName.c_str(), &isVisualOn);
                        
                        if (isVisualOn != oldState) {
                            float timeNow = (float)ImGui::GetTime();
                            if (timeNow - lastToggleTime[getchar.charName] > 0.5f) toggleCounter[getchar.charName] = 0;
                            toggleCounter[getchar.charName]++;
                            lastToggleTime[getchar.charName] = timeNow;

                            if (toggleCounter[getchar.charName] >= 3) {
                                if (favorites.count(getchar.charName)) favorites.erase(getchar.charName);
                                else favorites.insert(getchar.charName);
                                toggleCounter[getchar.charName] = 0;
                            }

                            ui_ToggleStates[getchar.charName] = isVisualOn;
                            if (isVisualOn) {
                                for (const auto& other : charData) {
                                    if (other.charName != getchar.charName) ui_ToggleStates[other.charName] = false;
                                }
                                executeCharIdx = idx;
                            }
                        }
                        ImGui::PopStyleVar();
                        ImGui::PopStyleColor();
                        ImGui::PopID();
                    }
                }
            }
            break;

    case 2:
        if (!itemData.empty()) {
            std::vector<int> allIndices(itemData.size());
            std::iota(allIndices.begin(), allIndices.end(), 0);
            
            std::sort(allIndices.begin(), allIndices.end(), [&](int a, int b) {
                bool aFav = favorites.count(itemData[a].itemName);
                bool bFav = favorites.count(itemData[b].itemName);
                if (aFav != bFav) return aFav > bFav;
                return a < b;
            });

            filteredIndices.clear();
            for (int idx : allIndices) {
                if (!searchLower.empty() && ToLower(itemData[idx].itemName).find(searchLower) == std::string::npos) continue;
                filteredIndices.push_back(idx);
            }

            clipper.Begin((int)filteredIndices.size());
            while (clipper.Step()) {
                for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; i++) {
                    int idx = filteredIndices[i];
                    const auto& currentItem = itemData[idx];
                    ImGui::PushID(idx);

                    RenderRarityBadge(currentItem.itemName.c_str());
                    std::string cleanName = GetCleanName(currentItem.itemName);

                    ImVec4 textColor = favorites.count(currentItem.itemName) ? ImVec4(1.0f, 0.8f, 0.0f, 1.0f) : ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
                    ImGui::PushStyleColor(ImGuiCol_Text, textColor);
                    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8, 8));

                    bool isVisualOn = ui_ToggleStates[currentItem.itemName];
                    bool oldState = isVisualOn;
                    
                    RenderStyledToggle(cleanName.c_str(), &isVisualOn);
                    
                    if (isVisualOn != oldState) {
                        float timeNow = (float)ImGui::GetTime();
                        if (timeNow - lastToggleTime[currentItem.itemName] > 0.5f) toggleCounter[currentItem.itemName] = 0;
                        toggleCounter[currentItem.itemName]++;
                        lastToggleTime[currentItem.itemName] = timeNow;

                        if (toggleCounter[currentItem.itemName] >= 3) {
                            if (favorites.count(currentItem.itemName)) favorites.erase(currentItem.itemName);
                            else favorites.insert(currentItem.itemName);
                            toggleCounter[currentItem.itemName] = 0;
                        }

                        ui_ToggleStates[currentItem.itemName] = isVisualOn;
                        if (isVisualOn) {
                            std::string currentBase = GetBaseWeaponName(currentItem.itemName);
                            for (const auto& other : itemData) {
                                if (other.itemName != currentItem.itemName && GetBaseWeaponName(other.itemName) == currentBase) {
                                    ui_ToggleStates[other.itemName] = false;
                                }
                            }
                            executeWeaponIdx = idx;
                        }
                    }
                    ImGui::PopStyleVar();
                    ImGui::PopStyleColor();
                    ImGui::PopID();

                }
            }
        } else {
            ImGui::Spacing();
            ImGui::SetCursorPosX(ImGui::GetContentRegionAvail().x * 0.2f);
            ImGui::TextColored(ImVec4(1.0f, 0.5f, 0.5f, 1.0f), ICON_FA_EXCLAMATION_TRIANGLE " No weapon skins loaded");
        }
        break;

    case 3:
        if (!watch.empty()) {
            std::vector<int> allIndices(watch.size());
            std::iota(allIndices.begin(), allIndices.end(), 0);
            
            std::sort(allIndices.begin(), allIndices.end(), [&](int a, int b) {
                bool aFav = favorites.count(watch[a].watchname);
                bool bFav = favorites.count(watch[b].watchname);
                if (aFav != bFav) return aFav > bFav;
                return a < b;
            });

            filteredIndices.clear();
            for (int idx : allIndices) {
                if (!searchLower.empty() && ToLower(watch[idx].watchname).find(searchLower) == std::string::npos) continue;
                if (watch[idx].watchname.find("Watch") == std::string::npos || watch[idx].watchname.find("Face") != std::string::npos) continue;
                filteredIndices.push_back(idx);
            }
            
            clipper.Begin((int)filteredIndices.size());
            while (clipper.Step()) {
                for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; i++) {
                    int idx = filteredIndices[i];
                    const auto& forwatch = watch[idx];
                    ImGui::PushID(idx);

                    RenderRarityBadge(forwatch.watchname.c_str());
                    std::string cleanName = GetCleanName(forwatch.watchname);

                    ImVec4 textColor = favorites.count(forwatch.watchname) ? ImVec4(1.0f, 0.8f, 0.0f, 1.0f) : ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
                    ImGui::PushStyleColor(ImGuiCol_Text, textColor);
                    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8, 8));
                    
                    bool isVisualOn = ui_ToggleStates[forwatch.watchname];
                    bool oldState = isVisualOn;
                    RenderStyledToggle(cleanName.c_str(), &isVisualOn);
                    
                    if (isVisualOn != oldState) {
                        float timeNow = (float)ImGui::GetTime();
                        if (timeNow - lastToggleTime[forwatch.watchname] > 0.5f) toggleCounter[forwatch.watchname] = 0;
                        toggleCounter[forwatch.watchname]++;
                        lastToggleTime[forwatch.watchname] = timeNow;

                        if (toggleCounter[forwatch.watchname] >= 3) {
                            if (favorites.count(forwatch.watchname)) favorites.erase(forwatch.watchname);
                            else favorites.insert(forwatch.watchname);
                            toggleCounter[forwatch.watchname] = 0;
                        }

                        ui_ToggleStates[forwatch.watchname] = isVisualOn;
                        if (isVisualOn) {
                            for (const auto& other : watch) {
                                if (other.watchname != forwatch.watchname) ui_ToggleStates[other.watchname] = false;
                            }
                            executeWatchIdx = idx;
                        }
                    }
                    ImGui::PopStyleVar();
                    ImGui::PopStyleColor();
                    ImGui::PopID();
                }
            }
        }
        break;

    case 4:
        if (!deadboxF.empty()) {
            std::vector<int> allIndices(deadboxF.size());
            std::iota(allIndices.begin(), allIndices.end(), 0);
            
            std::sort(allIndices.begin(), allIndices.end(), [&](int a, int b) {
                bool aFav = favorites.count(deadboxF[a].deadname);
                bool bFav = favorites.count(deadboxF[b].deadname);
                if (aFav != bFav) return aFav > bFav;
                return a < b;
            });

            filteredIndices.clear();
            for (int idx : allIndices) {
                if (!searchLower.empty() && ToLower(deadboxF[idx].deadname).find(searchLower) == std::string::npos) continue;
                filteredIndices.push_back(idx);
            }

            clipper.Begin((int)filteredIndices.size());
            while (clipper.Step()) {
                for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; i++) {
                    int idx = filteredIndices[i];
                    const auto& deadx = deadboxF[idx];
                    ImGui::PushID(idx);

                    RenderRarityBadge(deadx.deadname.c_str());
                    std::string cleanName = GetCleanName(deadx.deadname);

                    ImVec4 textColor = favorites.count(deadx.deadname) ? ImVec4(1.0f, 0.8f, 0.0f, 1.0f) : ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
                    ImGui::PushStyleColor(ImGuiCol_Text, textColor);
                    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8, 8));
                    
                    bool isVisualOn = ui_ToggleStates[deadx.deadname];
                    bool oldState = isVisualOn;
                    RenderStyledToggle(cleanName.c_str(), &isVisualOn);
                    
                    if (isVisualOn != oldState) {
                        float timeNow = (float)ImGui::GetTime();
                        if (timeNow - lastToggleTime[deadx.deadname] > 0.5f) toggleCounter[deadx.deadname] = 0;
                        toggleCounter[deadx.deadname]++;
                        lastToggleTime[deadx.deadname] = timeNow;

                        if (toggleCounter[deadx.deadname] >= 3) {
                            if (favorites.count(deadx.deadname)) favorites.erase(deadx.deadname);
                            else favorites.insert(deadx.deadname);
                            toggleCounter[deadx.deadname] = 0;
                        }

                        ui_ToggleStates[deadx.deadname] = isVisualOn;
                        if (isVisualOn) {
                            for (const auto& other : deadboxF) {
                                if (other.deadname != deadx.deadname) ui_ToggleStates[other.deadname] = false;
                            }
                            executeDeadboxIdx = idx;
                        }
                    }
                    ImGui::PopStyleVar();
                    ImGui::PopStyleColor();
                    ImGui::PopID();
                }
            }
        }
        break;

    case 5:
        if (!dropplane.empty()) {
            std::vector<int> allIndices(dropplane.size());
            std::iota(allIndices.begin(), allIndices.end(), 0);
            
            std::sort(allIndices.begin(), allIndices.end(), [&](int a, int b) {
                bool aFav = favorites.count(dropplane[a].planename);
                bool bFav = favorites.count(dropplane[b].planename);
                if (aFav != bFav) return aFav > bFav;
                return a < b;
            });

            filteredIndices.clear();
            for (int idx : allIndices) {
                if (!searchLower.empty() && ToLower(dropplane[idx].planename).find(searchLower) == std::string::npos) continue;
                filteredIndices.push_back(idx);
            }

            clipper.Begin((int)filteredIndices.size());
            while (clipper.Step()) {
                for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; i++) {
                    int idx = filteredIndices[i];
                    const auto& planex = dropplane[idx];
                    ImGui::PushID(idx);

                    RenderRarityBadge(planex.planename.c_str());
                    std::string cleanName = GetCleanName(planex.planename);

                    ImVec4 textColor = favorites.count(planex.planename) ? ImVec4(1.0f, 0.8f, 0.0f, 1.0f) : ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
                    ImGui::PushStyleColor(ImGuiCol_Text, textColor);
                    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8, 8));
                    
                    bool isVisualOn = ui_ToggleStates[planex.planename];
                    bool oldState = isVisualOn;
                    RenderStyledToggle(cleanName.c_str(), &isVisualOn);
                    
                    if (isVisualOn != oldState) {
                        float timeNow = (float)ImGui::GetTime();
                        if (timeNow - lastToggleTime[planex.planename] > 0.5f) toggleCounter[planex.planename] = 0;
                        toggleCounter[planex.planename]++;
                        lastToggleTime[planex.planename] = timeNow;

                        if (toggleCounter[planex.planename] >= 3) {
                            if (favorites.count(planex.planename)) favorites.erase(planex.planename);
                            else favorites.insert(planex.planename);
                            toggleCounter[planex.planename] = 0;
                        }

                        ui_ToggleStates[planex.planename] = isVisualOn;
                        if (isVisualOn) {
                            for (const auto& other : dropplane) {
                                if (other.planename != planex.planename) ui_ToggleStates[other.planename] = false;
                            }
                            executePlaneIdx = idx;
                        }
                    }
                    ImGui::PopStyleVar();
                    ImGui::PopStyleColor();
                    ImGui::PopID();
                }
            }
        }
        break;

case 6:
    if (!snowboardData.empty()) {
        std::vector<int> allIndices(snowboardData.size());
        std::iota(allIndices.begin(), allIndices.end(), 0);
        
        std::sort(allIndices.begin(), allIndices.end(), [&](int a, int b) {
            bool aFav = favorites.count(snowboardData[a].skinName);
            bool bFav = favorites.count(snowboardData[b].skinName);
            if (aFav != bFav) return aFav > bFav;
            return a < b;
        });

        filteredIndices.clear();
        for (int idx : allIndices) {
            if (!searchLower.empty() && ToLower(snowboardData[idx].skinName).find(searchLower) == std::string::npos) continue;
            filteredIndices.push_back(idx);
        }

        clipper.Begin((int)filteredIndices.size());
        while (clipper.Step()) {
            for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; i++) {
                int idx = filteredIndices[i];
                const auto& sb = snowboardData[idx];
                ImGui::PushID(idx);

                RenderRarityBadge(sb.skinName.c_str());
                std::string cleanName = GetCleanName(sb.skinName);

                ImVec4 textColor = favorites.count(sb.skinName) ? ImVec4(1.0f, 0.8f, 0.0f, 1.0f) : ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
                ImGui::PushStyleColor(ImGuiCol_Text, textColor);
                ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8, 8));

                bool isVisualOn = ui_ToggleStates[sb.skinName];
                bool oldState = isVisualOn;
                RenderStyledToggle(cleanName.c_str(), &isVisualOn);

                if (isVisualOn != oldState) {
                    float timeNow = (float)ImGui::GetTime();
                    if (timeNow - lastToggleTime[sb.skinName] > 0.5f) toggleCounter[sb.skinName] = 0;
                    toggleCounter[sb.skinName]++;
                    lastToggleTime[sb.skinName] = timeNow;

                    if (toggleCounter[sb.skinName] >= 3) {
                        if (favorites.count(sb.skinName)) favorites.erase(sb.skinName);
                        else favorites.insert(sb.skinName);
                        toggleCounter[sb.skinName] = 0;
                    }

                    ui_ToggleStates[sb.skinName] = isVisualOn;
                    if (isVisualOn) {
                        for (const auto& other : snowboardData) {
                            if (other.skinName != sb.skinName) ui_ToggleStates[other.skinName] = false;
                        }
                        SelectSnowboardSkin(sb.skinId);
                    }
                }

                ImGui::PopStyleVar();
                ImGui::PopStyleColor();
                ImGui::PopID();
            }
        }
    } else {
        ImGui::Spacing();
        ImGui::SetCursorPosX(ImGui::GetContentRegionAvail().x * 0.2f);
        ImGui::TextColored(ImVec4(1.0f, 0.5f, 0.5f, 1.0f), ICON_FA_EXCLAMATION_TRIANGLE " No snowboard skins loaded");
    }
    break;

    }
    ImGui::EndChild(); 

    if (executeCharIdx != -1) {
        const auto& getchar = charData[executeCharIdx];
        if (CharacterModelConfigInstance.size() > 0 && itemResourceConfigInstance.size() > 0 && RoleConfConfigInstance.size() > 0 && RolePackConfConfigInstance.size() > 0 && BRDeadboxSkinConfigInstance.size() > 0) {
            
            int selectedTraitor1P = g_targetCharacters[g_selectedTargetCharIndex].name == "Charly" ? 710001101 : g_targetCharacters[g_selectedTargetCharIndex].traitor1p;
            CharacterModelFields* targetCharacter1P = nullptr;
            
            if (cachedCharacterModels.find(selectedTraitor1P) != cachedCharacterModels.end()) {
                targetCharacter1P = (CharacterModelFields*)cachedCharacterModels[selectedTraitor1P];
            } else {
                for (auto charModel : CharacterModelConfigInstance) {
                    if (!charModel) continue;
                    CharacterModelFields* characterfields = (CharacterModelFields*)((uintptr_t)charModel + 0x10);
                    if (characterfields->Traitor1P == selectedTraitor1P) {
                        targetCharacter1P = characterfields;
                        cachedCharacterModels[selectedTraitor1P] = (uintptr_t)characterfields;
                        break;
                    }
                }
            }
            if (targetCharacter1P) {
                targetCharacter1P->BRBagModel         = getchar.charModel[0];
                targetCharacter1P->BRHeadModel        = getchar.charModel[1];
                targetCharacter1P->BRLobby            = getchar.charModel[2];
                targetCharacter1P->BRModel            = getchar.charModel[3];
                targetCharacter1P->BindEffect1P       = getchar.charModel[4];
                targetCharacter1P->ChangeClipEffect1P = getchar.charModel[5];
                targetCharacter1P->DefaultModelID     = getchar.charModel[6];
                targetCharacter1P->Guarder1P          = getchar.charModel[7];
                targetCharacter1P->Guarder3P          = getchar.charModel[8];
                targetCharacter1P->GuarderBagModel    = getchar.charModel[9];
                targetCharacter1P->GuarderHeadModel   = getchar.charModel[10];
                targetCharacter1P->GuarderLobby       = getchar.charModel[11];
            }

            int selectedTraitor3P = g_targetCharacters[g_selectedTargetCharIndex].name == "Charly" ? 710001102 : g_targetCharacters[g_selectedTargetCharIndex].traitor3p;
            CharacterModelFields* targetCharacter3P = nullptr;
            
            if (cachedCharacterModels.find(selectedTraitor3P) != cachedCharacterModels.end()) {
                targetCharacter3P = (CharacterModelFields*)cachedCharacterModels[selectedTraitor3P];
            } else {
                for (auto charModel : CharacterModelConfigInstance) {
                    if (!charModel) continue;
                    CharacterModelFields* characterfields = (CharacterModelFields*)((uintptr_t)charModel + 0x10);
                    if (characterfields->Traitor3P == selectedTraitor3P) {
                        targetCharacter3P = characterfields;
                        cachedCharacterModels[selectedTraitor3P] = (uintptr_t)characterfields;
                        break;
                    }
                }
            }
            if (targetCharacter3P) {
                targetCharacter3P->BRBagModel         = getchar.charModel[0];
                targetCharacter3P->BRHeadModel        = getchar.charModel[1];
                targetCharacter3P->BRLobby            = getchar.charModel[2];
                targetCharacter3P->BRModel            = getchar.charModel[3];
                targetCharacter3P->BindEffect1P       = getchar.charModel[4];
                targetCharacter3P->ChangeClipEffect1P = getchar.charModel[5];
                targetCharacter3P->DefaultModelID     = getchar.charModel[6];
                targetCharacter3P->Guarder1P          = getchar.charModel[7];
                targetCharacter3P->Guarder3P          = getchar.charModel[8];
                targetCharacter3P->GuarderBagModel    = getchar.charModel[9];
                targetCharacter3P->GuarderHeadModel   = getchar.charModel[10];
                targetCharacter3P->GuarderLobby       = getchar.charModel[11];
            }

            int selectedItemFieldsID = g_targetCharacters[g_selectedTargetCharIndex].name == "Charly" ? 100301208 : g_targetCharacters[g_selectedTargetCharIndex].itemID;
            ItemResourceFields* targetItem = nullptr;
            
            if (cachedItemResources.find(selectedItemFieldsID) != cachedItemResources.end()) {
                targetItem = (ItemResourceFields*)cachedItemResources[selectedItemFieldsID];
            } else {
                for (auto itemRes : itemResourceConfigInstance) {
                    if (!itemRes) continue;
                    ItemResourceFields* itemFields = (ItemResourceFields*)((uintptr_t)itemRes + 0x10);
                    if (itemFields->ID == selectedItemFieldsID) {
                        targetItem = itemFields;
                        cachedItemResources[selectedItemFieldsID] = (uintptr_t)itemFields;
                        break;
                    }
                }
            }
            if (targetItem) {
                targetItem->FxAssetID         = getchar.charRes[0];
                targetItem->InventoryModelID  = getchar.charRes[1];
                targetItem->ModelAssetIDRaw   = getchar.charRes[2];
                targetItem->UISmallSpriteName = getchar.charRes2[0];
                targetItem->UIMiniSpriteName  = getchar.charRes2[1];
                targetItem->UISpriteName      = getchar.charRes2[2];
                targetItem->UISquareSpriteName= getchar.charRes2[3];
            }

            int selectedRoleFID = g_targetCharacters[g_selectedTargetCharIndex].name == "Charly" ? 100301208 : g_targetCharacters[g_selectedTargetCharIndex].roleID;
            RoleConfFields* targetRole = nullptr;
            
            if (cachedRoleConfs.find(selectedRoleFID) != cachedRoleConfs.end()) {
                targetRole = (RoleConfFields*)cachedRoleConfs[selectedRoleFID];
            } else {
                for (auto roles : RoleConfConfigInstance) {
                    if (!roles) continue;
                    RoleConfFields* roleF = (RoleConfFields*)((uintptr_t)roles + 0x10);
                    if (roleF->ID == selectedRoleFID) {
                        targetRole = roleF;
                        cachedRoleConfs[selectedRoleFID] = (uintptr_t)roleF;
                        break;
                    }
                }
            }
            if (targetRole) {
                targetRole->roleLeftArmID        = getchar.charRole[0];
                targetRole->roleFinalSuitID      = getchar.charRole[1];
                targetRole->roleBasicHologramID  = getchar.charRole[2];
                targetRole->ColorID              = getchar.charRole[3];
                targetRole->ColorSubID           = getchar.charRole[4];
                targetRole->ShowRare             = getchar.charRole[5];
                targetRole->RoleLvGroupID        = getchar.charRole[6];
                targetRole->RolePackID           = getchar.charRole[7];
                targetRole->LOCID_Name           = getchar.charRole2[0];
            }

            int selectedRolePackID = g_targetCharacters[g_selectedTargetCharIndex].rolepackID;
            for (auto pack : RolePackConfConfigInstance) {
                if (!pack) continue;
                RolePackFields* packfields = (RolePackFields*)((uintptr_t)pack + 0x10);
                if (packfields->RolePackID == selectedRolePackID) {
                    packfields->EntryAnimID = getchar.charPack[1];
                    packfields->GestureId = getchar.charPack[2];
                    packfields->HandEffectUI = getchar.charPack[3];
                    packfields->LoadingFrame = getchar.charPack[4];
                    packfields->KillStreakSkinID = getchar.charPack[5];
                }
            }

            if (getchar.charExec[0] != 0) {
                bool patched = false;

                for (auto exec : ExecutionConfConfigInstance) {
                    if (!exec || !Tools::IsPtrValid(exec)) continue;
                    auto* ef = (ExecutionConfFields*)((uintptr_t)exec + 0x10);
                    if (!Tools::IsPtrValid(ef)) continue;

                    if (!ef->IsGeneric && ef->BelongRoleID == selectedRoleFID) {
                        ef->ExecutionID = getchar.charExec[0];
                        ef->ExecutionID_3p = getchar.charExec[1];
                        patched = true;
                        break;
                    }
                }

                if (!patched) {
                    for (auto exec : ExecutionConfConfigInstance) {
                        if (!exec || !Tools::IsPtrValid(exec)) continue;
                        auto* ef = (ExecutionConfFields*)((uintptr_t)exec + 0x10);
                        if (!Tools::IsPtrValid(ef)) continue;

                        if (ef->IsGeneric) {
                            ef->ExecutionID = getchar.charExec[0];
                            ef->ExecutionID_3p = getchar.charExec[1];
                        }
                    }
                }
            }
        }
    }

    if (executeWeaponIdx != -1 && !itemData.empty()) {
        auto getitem = itemData[executeWeaponIdx];
        
        baseID  = getitem.WeaponConf[0];
        extraID = getitem.WeaponExtra[0];
        skinID  = getitem.WeaponConf[2];
        itemID  = getitem.Item2Inventory[0];
        lootID  = getitem.Item2Inventory[3];

        for (auto item : itemInventoryInstance) {
            if (!item) continue;
            Item2InventoryFields* item2Fields = (Item2InventoryFields*)((uintptr_t)item + 0x20);
            if (item2Fields->ItemID == itemID || item2Fields->ItemID == lootID) {
                item2Fields->WeaponAssetGroupID = getitem.Item2Inventory[1];
                item2Fields->WeaponIconID = getitem.Item2Inventory[2];
            }
        }

        for (auto conf : weaponConfInstance) {
            if (!conf) continue;
            WeaponConfFields* weaponconfFields = (WeaponConfFields*)((uintptr_t)conf + 0x20);
            if (baseID == weaponconfFields->ID || extraID == weaponconfFields->ID || 
                skinID == weaponconfFields->ID || itemID == weaponconfFields->ID || 
                lootID == weaponconfFields->ID) {
                
                weaponconfFields->DefWeaponSkinID = skinID;
                weaponconfFields->DefaultKillBrocast = getitem.WeaponConf[3];
                weaponconfFields->ExternalUnVisible = true;

                for (auto skinConf : weaponConfInstance) {
                    if (!skinConf) continue;
                    WeaponConfFields* skinFields = (WeaponConfFields*)((uintptr_t)skinConf + 0x20);
                    if (skinFields->ID == skinID) {
                        weaponconfFields->LOCID_Name = skinFields->LOCID_Name;
                        break;
                    }
                }
                if (baseID == weaponconfFields->ID) {
                    weaponconfFields->ColorID = getitem.WeaponConf[1];
                }
            }
        }

        if (getitem.WeaponExtra[4] > 0) {
            activeKillEffects[baseID] = getitem.WeaponExtra[4];
            activeKillEffects[extraID] = getitem.WeaponExtra[4];
            activeKillEffects[skinID] = getitem.WeaponExtra[4];
            activeKillEffects[itemID] = getitem.WeaponExtra[4];
            activeKillEffects[lootID] = getitem.WeaponExtra[4];
        }

        auto patchWeaponExtra = [&](int targetID) {
            if (targetID <= 0) return;
            WeaponConfExtraFields* wef = nullptr;
            if (cachedWeaponExtras.find(targetID) != cachedWeaponExtras.end()) {
                wef = (WeaponConfExtraFields*)cachedWeaponExtras[targetID];
            } else {
                for (auto extra : weaponExtraInstance) {
                    if (!extra) continue;
                    WeaponConfExtraFields* fields = (WeaponConfExtraFields*)((uintptr_t)extra + 0x10);
                    if (fields->ID == targetID) {
                        wef = fields;
                        cachedWeaponExtras[targetID] = (uintptr_t)fields;
                        break;
                    }
                }
            }
            if (wef) {
                std::string nameLower = ToLower(getitem.itemName);
                if (nameLower.find("[mythic]") != std::string::npos || nameLower.find("[m]") != std::string::npos) {
                    wef->DefaultMythicArmor = getitem.WeaponExtra[1];
                    if (nameLower.find("eclipse phaser") == std::string::npos && 
                        nameLower.find("ice drake") == std::string::npos && 
                        nameLower.find("neon legend") == std::string::npos && 
                        nameLower.find("divine smite") == std::string::npos && 
                        nameLower.find("radiance") == std::string::npos && 
                        nameLower.find("demonsong") == std::string::npos && 
                        nameLower.find("amoeba") == std::string::npos && 
                        nameLower.find("morningstar") == std::string::npos && 
                        nameLower.find("nautilus") == std::string::npos && 
                        nameLower.find("dark frontier") == std::string::npos && 
                        nameLower.find("double edge") == std::string::npos && 
                        nameLower.find("artifact") == std::string::npos && 
                        nameLower.find("ascended") == std::string::npos) {
                        
                        wef->DefaultMythicSig = getitem.WeaponExtra[2];
                    }
                }
                wef->DefaultDeadReplayEffectId = getitem.WeaponExtra[3];
                wef->DefaultKillEffectId = getitem.WeaponExtra[4];
            }
        };

        patchWeaponExtra(baseID);
        patchWeaponExtra(extraID);
        patchWeaponExtra(skinID);
        patchWeaponExtra(itemID);
        patchWeaponExtra(lootID);

        for (auto asset : weaponAssetGroupInstance) {
            if (!asset) continue;
            WeaponAssetGroupFields* weaponAssetFields = (WeaponAssetGroupFields*)((uintptr_t)asset + 0x40);
            if (weaponAssetFields->Id == getitem.WeaponAsset[0]) {
                if (getitem.WeaponAsset[1] / 10 == getitem.WeaponAsset[2] / 10 && getitem.WeaponAsset[1] > 0) {
                    weaponAssetFields->FireEffectGroupID = getitem.WeaponAsset[1];
                }
            }
        }

        auto patchItemResource = [&](int targetID) {
            if (targetID <= 0) return;
            ItemResourceFields* irf = nullptr;
            if (cachedItemResources.find(targetID) != cachedItemResources.end()) {
                irf = (ItemResourceFields*)cachedItemResources[targetID];
            } else {
                for (auto itemResource : itemResourceConfigInstance) {
                    if (!itemResource) continue;
                    ItemResourceFields* fields = (ItemResourceFields*)((uintptr_t)itemResource + 0x10);
                    if (fields->ID == targetID) {
                        irf = fields;
                        cachedItemResources[targetID] = (uintptr_t)fields;
                        break;
                    }
                }
            }
            if (irf) {
                irf->FxAssetID = getitem.ItemResInt[0];
                irf->InventoryModelID = getitem.ItemResInt[1];
                irf->ModelAssetIDRaw = getitem.ItemResInt[2];
                irf->UIMiniSpriteName = getitem.ItemRes[0];
                irf->UISmallSpriteName = getitem.ItemRes[1];
                irf->UISpriteName = getitem.ItemRes[2];
                irf->UISquareSpriteName = getitem.ItemRes[3];
            }
        };

        patchItemResource(skinID);
        patchItemResource(itemID);
        patchItemResource(lootID);
        patchItemResource(extraID);
        patchItemResource(baseID);

        int fireEffectID = 0;
        for (auto asset : weaponAssetGroupInstance) {
            if (!asset) continue;
            WeaponAssetGroupFields* weaponAssetFields = (WeaponAssetGroupFields*)((uintptr_t)asset + 0x40);
            if (weaponAssetFields->Id == getitem.WeaponAsset[0]) {
                fireEffectID = weaponAssetFields->FireEffectGroupID;
                break;
            }
        }

        if (fireEffectID > 0) {
            for (auto fireConf : weaponFireEffectInstance) {
                if (!fireConf) continue;
                WeaponFireEffectFields* wfFields = (WeaponFireEffectFields*)((uintptr_t)fireConf + 0x10);
                if (wfFields->Id == fireEffectID) {
                    wfFields->LevelEffectDelayTimeUI = 0.1f;
                    wfFields->LevelEffectDelayTimeUI_King = 0.1f;
                    auto* killCountArray = *(Array<int>**)((uintptr_t)fireConf + 0x118);
                    if (killCountArray && Tools::IsPtrValid(killCountArray)) {
                        for (int k = 0; k < killCountArray->getLength(); ++k) killCountArray->m_Items[k] = 0;
                    }
                    auto* killCountArrayKing = *(Array<int>**)((uintptr_t)fireConf + 0x120);
                    if (killCountArrayKing && Tools::IsPtrValid(killCountArrayKing)) {
                        for (int k = 0; k < killCountArrayKing->getLength(); ++k) killCountArrayKing->m_Items[k] = 0;
                    }
                    break;
                }
            }
        }
    }

    if (executeWatchIdx != -1) {
        const auto& forwatch = watch[executeWatchIdx];
        int selectedTraitor1P = g_targetCharacters[g_selectedTargetCharIndex].name == "Charly" ? 710001101 : g_targetCharacters[g_selectedTargetCharIndex].traitor1p;
        
        if (cachedCharacterModels.find(selectedTraitor1P) != cachedCharacterModels.end()) {
            ((CharacterModelFields*)cachedCharacterModels[selectedTraitor1P])->BindEffect1P = forwatch.watchvalue;
        } else {
            for (auto charModel : CharacterModelConfigInstance) {
                if (!charModel) continue;
                CharacterModelFields* characterfields = (CharacterModelFields*)((uintptr_t)charModel + 0x10);
                if (characterfields->Traitor1P == selectedTraitor1P) {
                    characterfields->BindEffect1P = forwatch.watchvalue;
                    cachedCharacterModels[selectedTraitor1P] = (uintptr_t)characterfields;
                    break;
                }
            }
        }
    }

    if (executeDeadboxIdx != -1) {
        const auto& deadx = deadboxF[executeDeadboxIdx];
        BRDeadboxSkinFields* deadboxFields = nullptr;
        if (cachedDeadboxSkin != 0) {
            deadboxFields = (BRDeadboxSkinFields*)cachedDeadboxSkin;
            deadboxFields->ColorID = deadx.dead[0];
            deadboxFields->DeadBoxEffectAsset = deadx.dead[1];
            deadboxFields->Flag = deadx.dead[2];
            deadboxFields->FlagAsset = deadx.dead[3];
            deadboxFields->ModelAsset3P = deadx.dead[4];
            deadboxFields->ModelAssetUI = deadx.dead[5];
        } else {
            for (auto deadID : BRDeadboxSkinConfigInstance) {
                if (!deadID) continue;
                deadboxFields = (BRDeadboxSkinFields*)((uintptr_t)deadID + 0x10);
                if (deadboxFields->ID == 180300004) {
                    deadboxFields->ColorID = deadx.dead[0];
                    deadboxFields->DeadBoxEffectAsset = deadx.dead[1];
                    deadboxFields->Flag = deadx.dead[2];
                    deadboxFields->FlagAsset = deadx.dead[3];
                    deadboxFields->ModelAsset3P = deadx.dead[4];
                    deadboxFields->ModelAssetUI = deadx.dead[5];
                    cachedDeadboxSkin = (uintptr_t)deadboxFields;
                    break;
                }
            }
        }
    }

    if (executePlaneIdx != -1) {
        const auto& planex = dropplane[executePlaneIdx];
        BRDropPlaneSkinFields* dropplaneFields = nullptr;
        if (cachedPlaneSkin != 0) {
            dropplaneFields = (BRDropPlaneSkinFields*)cachedPlaneSkin;
            dropplaneFields->ColorID = planex.plane[0];
            dropplaneFields->ModelAsset1P = planex.plane[1];
            dropplaneFields->ModelAsset3P = planex.plane[2];
            dropplaneFields->ModelAssetCutScene = planex.plane[3];
            dropplaneFields->ModelAssetUI = planex.plane[4];
            dropplaneFields->Priority = planex.plane[5];
        } else {
            for (auto planeID : BRDropPlaneSkinConfigInstance) {
                if (!planeID) continue;
                dropplaneFields = (BRDropPlaneSkinFields*)((uintptr_t)planeID + 0x10);
                if (dropplaneFields->ID == 0) {
                    dropplaneFields->ColorID = planex.plane[0];
                    dropplaneFields->ModelAsset1P = planex.plane[1];
                    dropplaneFields->ModelAsset3P = planex.plane[2];
                    dropplaneFields->ModelAssetCutScene = planex.plane[3];
                    dropplaneFields->ModelAssetUI = planex.plane[4];
                    dropplaneFields->Priority = planex.plane[5];
                    cachedPlaneSkin = (uintptr_t)dropplaneFields;
                    break;
                }
            }
        }
    }

    if (showKeyboardWindow) {
        ImGuiIO& io = ImGui::GetIO();
        float kbHeight = io.DisplaySize.y * 0.47f; 
        
        ImGui::SetNextWindowPos(ImVec2(0, io.DisplaySize.y - kbHeight));
        ImGui::SetNextWindowSize(ImVec2(io.DisplaySize.x, kbHeight));
        
        ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.06f, 0.06f, 0.08f, 0.95f)); 
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10, 10));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);

        if (ImGui::Begin("Virtual Keyboard Full", &showKeyboardWindow, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoScrollbar)) {
            g_VirtualKeyboard.SetTarget((char*)g_SkinSearch.GetSearchQuery(), 256);
            g_VirtualKeyboard.Render(&showKeyboardWindow); 
        }
        ImGui::End();

        ImGui::PopStyleVar(2);
        ImGui::PopStyleColor();
    }

    ImGui::EndChild();
                    ImGui::PopStyleVar();
                    ImGui::PopStyleColor();
                }

static bool camoOff = true;
static bool camoDiamond = false;
static bool camoRedSprite = false;

if (tab == 6) {
    const float totalWidth = ImGui::GetContentRegionAvail().x;
    const float spacing = 8.0f;
    const float colW = (totalWidth - spacing) * 0.5f;
    const float childHeight = ImGui::GetContentRegionAvail().y;
    const float rowH_top = (childHeight - spacing) * 0.55f;
    const float rowH_bot = (childHeight - spacing) * 0.45f - spacing;

    const ImVec4 accentGreen(0.10f, 0.85f, 0.35f, 1.0f);
    const ImVec4 labelGray(0.65f, 0.65f, 0.65f, 1.0f);
    const ImVec4 white(1.0f, 1.0f, 1.0f, 1.0f);

    ImGui::BeginGroup();
    {
        ImGui::BeginChild("SettingsCfg##7", ImVec2(colW, rowH_top), true);
        {
            ImGui::TextColored(accentGreen, "CONFIGURATION");
            ImGui::Separator();
            ImGui::Dummy(ImVec2(0, 3));

            ImGui::TextColored(labelGray, "Logo Size");
            ImGui::SameLine(ImGui::GetContentRegionAvail().x - 42.0f);
            ImGui::TextDisabled("%.0f%%", ((logoSize - 30.0f) / 120.0f) * 100.0f);
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 4.0f);
            RenderStyledSlider("##Size", &logoSize, 30.0f, 150.0f);

            ImGui::Dummy(ImVec2(0, 4));

            ImGui::TextColored(labelGray, "Logo Opacity");
            ImGui::SameLine(ImGui::GetContentRegionAvail().x - 42.0f);
            ImGui::TextDisabled("%.0f%%", logoOpacitySlider);
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 4.0f);
            RenderStyledSlider("##Opacity", &logoOpacitySlider, 0.0f, 100.0f);
        }
        ImGui::EndChild();

        ImGui::Dummy(ImVec2(0, spacing));

        ImGui::BeginChild("MenuCtrl##7", ImVec2(colW, rowH_bot), true);
        {
            ImGui::TextColored(accentGreen, "MENU CONTROLS");
            ImGui::Separator();
            ImGui::Dummy(ImVec2(0, 3));

            static bool saveTrigger = false;
            RenderStyledToggle("Save Features", &saveTrigger);
            if (saveTrigger) {
                saveAllConfig();
                saveTrigger = false;
            }
            ImGui::Dummy(ImVec2(0, 2));

            static bool loadTrigger = false;
            RenderStyledToggle("Load Features", &loadTrigger);
            if (loadTrigger) {
                if (loadAllConfig()) ImGui::OpenPopup("Config Loaded");
                else ImGui::OpenPopup("Config Error");
                loadTrigger = false;
            }
            ImGui::Dummy(ImVec2(0, 2));

            static bool tempHideTrigger = false;
            RenderStyledToggle(tempHideTrigger ? "Show Menu" : "Hide Menu", &tempHideTrigger);
            if (tempHideTrigger) {
                forceHideLogo = true;
                isMenuVisible = false;
                tempHideTrigger = false;
            }
            ImGui::Dummy(ImVec2(0, 2));

            RenderStyledToggle("Stream Hide", &g_HideFromRecord);
            ImGui::Dummy(ImVec2(0, 2));

            RenderStyledToggle(Config.ExtraMenu.ClearDisplay ? "Show Info" : "Hide Info", &Config.ExtraMenu.ClearDisplay);
        }
        ImGui::EndChild();
    }
    ImGui::EndGroup();

    ImGui::SameLine(0, spacing);

    ImGui::BeginGroup();
    {
        ImGui::BeginChild("RechargePanel##7", ImVec2(colW, rowH_top), true);
        {
            ImDrawList* rdl = ImGui::GetWindowDrawList();
            const ImVec2 rMin = ImGui::GetWindowPos();
            const ImVec2 rSz = ImGui::GetWindowSize();

            ImGui::TextColored(accentGreen, "NULL-BYTE  RECHARGE");
            ImGui::Separator();
            ImGui::Dummy(ImVec2(0, 4));

            const float innerW = ImGui::GetContentRegionAvail().x;
            static const char* plans[]  = { "3 DAYS", "7 DAYS", "15 DAYS", "30 DAYS", "LIFETIME" };
            static const char* prices[] = { "PHP 100", "PHP 150", "PHP 280", "PHP 400", "PHP 800" };
            static const ImU32 planColors[] = {
                IM_COL32(200, 200, 200, 255),
                IM_COL32(200, 200, 200, 255),
                IM_COL32(200, 200, 200, 255),
                IM_COL32(200, 200, 200, 255),
                IM_COL32(255, 215, 60, 255)
            };
            static const ImU32 badgeColors[] = {
                IM_COL32(18, 110, 45, 220),
                IM_COL32(18, 110, 45, 220),
                IM_COL32(18, 110, 45, 220),
                IM_COL32(18, 110, 45, 220),
                IM_COL32(130, 90, 5, 220)
            };
            static const ImU32 priceTextColors[] = {
                IM_COL32(60, 240, 110, 255),
                IM_COL32(60, 240, 110, 255),
                IM_COL32(60, 240, 110, 255),
                IM_COL32(60, 240, 110, 255),
                IM_COL32(255, 215, 60, 255)
            };
            const float availH = ImGui::GetContentRegionAvail().y;
            const int nPlans = 5;
            const float totalGaps = 3.0f * (nPlans - 1);
            const float tgRowH = 22.0f;
            const float rowH = (availH - totalGaps - tgRowH - 8.0f) / (float)nPlans;
            const float clampedRowH = (rowH < 22.0f) ? 22.0f : (rowH > 38.0f ? 38.0f : rowH);
            const float gapY = 3.0f;

            static ImVec2 cachedPlanSz[5] = {};
            static ImVec2 cachedPriceSz[5] = {};
            static bool szCached = false;
            if (!szCached) {
                for (int i = 0; i < nPlans; ++i) {
                    cachedPlanSz[i]  = ImGui::CalcTextSize(plans[i]);
                    cachedPriceSz[i] = ImGui::CalcTextSize(prices[i]);
                }
                szCached = true;
            }

            for (int i = 0; i < nPlans; i++) {
                ImVec2 rowMin = ImGui::GetCursorScreenPos();
                ImVec2 rowMax = ImVec2(rowMin.x + innerW, rowMin.y + clampedRowH);

                bool isLifetime = (i == nPlans - 1);
                ImU32 rowBg = isLifetime
                    ? IM_COL32(30, 22, 5, 220)
                    : ((i % 2 == 0) ? IM_COL32(18, 18, 22, 210) : IM_COL32(10, 10, 14, 185));
                rdl->AddRectFilled(rowMin, rowMax, rowBg, 5.0f);

                ImU32 borderCol = isLifetime ? IM_COL32(140, 100, 5, 180) : IM_COL32(20, 100, 200, 100);
                rdl->AddRect(rowMin, rowMax, borderCol, 5.0f, 0, isLifetime ? 1.4f : 1.0f);

                if (isLifetime) {
                    rdl->AddRectFilled(rowMin, ImVec2(rowMin.x + 3.0f, rowMax.y), IM_COL32(200, 150, 10, 200), 5.0f);
                } else {
                    rdl->AddRectFilled(rowMin, ImVec2(rowMin.x + 3.0f, rowMax.y), IM_COL32(20, 120, 220, 160), 5.0f);
                }

                float planTextY = rowMin.y + (clampedRowH - cachedPlanSz[i].y) * 0.5f;
                rdl->AddText(ImVec2(rowMin.x + 14.0f, planTextY), planColors[i], plans[i]);

                float badgeW = cachedPriceSz[i].x + 20.0f;
                float badgeX0 = rowMax.x - badgeW - 6.0f;
                float badgePad = (clampedRowH > 26.0f) ? 4.0f : 2.0f;
                float badgeY0 = rowMin.y + badgePad;
                float badgeX1 = rowMax.x - 6.0f;
                float badgeY1 = rowMax.y - badgePad;
                rdl->AddRectFilled(ImVec2(badgeX0, badgeY0), ImVec2(badgeX1, badgeY1), badgeColors[i], 4.0f);
                rdl->AddRect(ImVec2(badgeX0, badgeY0), ImVec2(badgeX1, badgeY1),
                    isLifetime ? IM_COL32(180, 130, 10, 120) : IM_COL32(20, 150, 255, 80), 4.0f, 0, 1.0f);
                float priceTextY = rowMin.y + (clampedRowH - cachedPriceSz[i].y) * 0.5f;
                rdl->AddText(ImVec2(badgeX0 + 10.0f, priceTextY), priceTextColors[i], prices[i]);

                ImGui::Dummy(ImVec2(innerW, clampedRowH));
                if (i < nPlans - 1) ImGui::Dummy(ImVec2(0, gapY));
            }

            ImGui::Dummy(ImVec2(0, 4));
            float tgLabelW = ImGui::CalcTextSize(ICON_FA_TELEGRAM " @qqxaii").x;
            ImGui::SetCursorPosX((innerW - tgLabelW) * 0.5f);
            ImGui::TextColored(ImVec4(0.15f, 0.60f, 1.0f, 0.90f), ICON_FA_TELEGRAM " @qqxaii");
        }
        ImGui::EndChild();

        ImGui::Dummy(ImVec2(0, spacing));

        ImGui::BeginChild("WeaponVis##7", ImVec2(colW, rowH_bot), true);
        {
            ImGui::TextColored(accentGreen, "WEAPON VISUALS");
            ImGui::Separator();
            ImGui::Dummy(ImVec2(0, 3));

            RenderStyledToggle(Config.ExtraMenu.Blueprints ? "Unlocked Blueprint" : "Unlock Blueprint", &Config.ExtraMenu.Blueprints);

            ImGui::Dummy(ImVec2(0, 4));
            ImGui::TextColored(labelGray, "Camo Override");
            ImGui::Separator();
            ImGui::Dummy(ImVec2(0, 2));

            static int selectedCamo = 0;

            if (ImGui::RadioButton("Off", selectedCamo == 0)) {
                selectedCamo = 0;
                camoOff = true; camoDiamond = false; camoRedSprite = false;
            }
            ImGui::SameLine(0, 14.0f);
            if (ImGui::RadioButton("Diamond", selectedCamo == 1)) {
                selectedCamo = 1;
                camoOff = false; camoDiamond = true; camoRedSprite = false;
                for (const auto& getitem : itemData) {
                    if (getitem.itemName.find("[M]") != std::string::npos || getitem.itemName.find("[L]") != std::string::npos) {
                        for (auto conf : weaponConfInstance) {
                            if (!conf) continue;
                            weaponconfFields = (WeaponConfFields*)((uintptr_t)conf + 0x20);
                            if (weaponconfFields->ID == getitem.WeaponConf[2]) weaponconfFields->DefWeaponSkinID = 0x1D37F758;
                        }
                    }
                }
            }
            ImGui::SameLine(0, 14.0f);
            if (ImGui::RadioButton("Red Sprite", selectedCamo == 2)) {
                selectedCamo = 2;
                camoOff = false; camoDiamond = false; camoRedSprite = true;
                for (const auto& getitem : itemData) {
                    if (getitem.itemName.find("[M]") != std::string::npos || getitem.itemName.find("[L]") != std::string::npos) {
                        for (auto conf : weaponConfInstance) {
                            if (!conf) continue;
                            weaponconfFields = (WeaponConfFields*)((uintptr_t)conf + 0x20);
                            if (weaponconfFields->ID == getitem.WeaponConf[2]) weaponconfFields->DefWeaponSkinID = 0x1D37F77E;
                        }
                    }
                }
            }
        }
        ImGui::EndChild();
    }
    ImGui::EndGroup();

    static bool enableAutoBestSkinAll = false;
    static bool autoDone = false;

    ImDrawList* dl4 = ImGui::GetWindowDrawList();
    float iW = ImGui::GetContentRegionAvail().x;
    ImVec2 cardMin = ImGui::GetCursorScreenPos();
    float cardH_est = 175.0f;

    dl4->AddRectFilled(cardMin,
                       { cardMin.x + iW, cardMin.y + cardH_est },
                       IM_COL32(8, 8, 8, 255), 8.0f);
    dl4->AddRect(cardMin,
                 { cardMin.x + iW, cardMin.y + cardH_est },
                 IM_COL32(25, 160, 65, 130), 8.0f, 0, 1.5f);
    dl4->AddRectFilled(cardMin,
                       { cardMin.x + iW, cardMin.y + 3.0f },
                       IM_COL32(25, 160, 65, 180), 8.0f);
    ImGui::Dummy({ iW, 0 });

    ImGui::SetCursorScreenPos({ cardMin.x + 10, cardMin.y + 6 });
    ImGui::TextColored(ImVec4(0.10f, 0.85f, 0.35f, 1.0f), "ONE CLICK BEST SKIN");

    ImGui::SetCursorPosX(8.0f);
    {
        float bW = iW - 16.0f, bH = 48.0f;
        ImVec2 bPos = ImGui::GetCursorScreenPos();
        ImGui::InvisibleButton("##bigapply", { bW, bH });
        bool bHov = ImGui::IsItemHovered();
        bool bAct = ImGui::IsItemActive();
        bool bClk = ImGui::IsItemClicked();

        ImU32 btnFill = bAct ? IM_COL32(15, 120, 50, 255)
                     : bHov ? IM_COL32(22, 170, 70, 255)
                            : IM_COL32(18, 140, 58, 220);
        dl4->AddRectFilled(bPos, { bPos.x + bW, bPos.y + bH }, IM_COL32(4, 4, 4, 255), 6.0f);
        dl4->AddRectFilled(bPos, { bPos.x + bW, bPos.y + bH }, btnFill, 6.0f);
        dl4->AddRect(bPos, { bPos.x + bW, bPos.y + bH },
                     bHov ? IM_COL32(80, 255, 140, 255) : IM_COL32(30, 180, 80, 120), 6.0f, 0, 1.8f);

        const char* btnTxt = "APPLY BEST SKIN + KILL EFFECTS - ALL GUNS";
        ImVec2 btSz = ImGui::CalcTextSize(btnTxt);
        dl4->AddText({ bPos.x + (bW - btSz.x) * 0.5f,
                       bPos.y + (bH - btSz.y) * 0.5f },
                     IM_COL32(230, 255, 235, 255), btnTxt);

        if (bClk) ApplyBestSkinToAllWeapons();
    }

    ImGui::Spacing();

    ImGui::SetCursorPosX(10.0f);
    RenderStyledToggle("Auto Apply Best Skin On Load", &enableAutoBestSkinAll);

    if (enableAutoBestSkinAll) {
        if (!bestSkinForWeapon.empty() && !autoDone) {
            ApplyBestSkinToAllWeapons();
            autoDone = true;
        }
    } else {
        autoDone = false;
    }

    ImGui::Spacing();

    ImGui::SetCursorPosX(8.0f);
    if (bestSkinForWeapon.empty()) {
        ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.0f, 1.0f), "! Open SKINHACKS tab first to load skins");
    } else {
        char rdy[64];
        snprintf(rdy, sizeof(rdy), ">>  %d weapons ready - tap APPLY above", (int)bestSkinForWeapon.size());
        ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.5f, 1.0f), "%s", rdy);
    }
    ImGui::Dummy({0, 6});

    if (ImGui::BeginPopupModal("Config Loaded", NULL, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Settings loaded successfully!");
        if (ImGui::Button("OK")) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
}

ImGui::End();
ImGui::PopStyleVar(2);
ImGui::PopStyleColor();
}
}
}

            if (Config.ExtraMenu.Range) {
                Patches.range.Modify();
            }
            else
            {
                Patches.range.Restore();
            }

            if (Config.ExtraMenu.Kinetic) {
                Patches.kinetic.Modify();
            }
            else
            {
                Patches.kinetic.Restore();
            }

            if (Config.ExtraMenu.Outline) {
                Patches.outline.Modify();
            }
            else
            {
                Patches.outline.Restore();
            }

            if (Config.ExtraMenu.Fps) {
                Patches.fpss.Modify();
            }
            else
            {
                Patches.fpss.Restore();
            }
			
			if (Config.ExtraMenu.Frame) {
                Patches.frame.Modify();
            }
            else
            {
                Patches.frame.Restore();
            }

            if (Config.ExtraMenu.Rpd) {
                Patches.rpd.Modify();
            }
            else
            {
                Patches.rpd.Restore();
            }

            if (Config.ExtraMenu.Grapss) {
                Patches.grap.Modify();
            }
            else
            {
                Patches.grap.Restore();
            }

            if (Config.ExtraMenu.WallHack) {
                Patches.A1.Modify();
            }
            else
            {
                Patches.A1.Restore();
            }

            if (Config.ExtraMenu.Parachute) {
                Patches.chute.Modify();
            }
            else
            {
                Patches.chute.Restore();
            }

            if (Config.ExtraMenu.AutoSnipe) {
                Patches.autosnipe.Modify();
            }
            else
            {
                Patches.autosnipe.Restore();
            }
			
			if (Config.ExtraMenu.Revive) {
                Patches.revive.Modify();
            }
            else
            {
                Patches.revive.Restore();
            }

            if (Config.ExtraMenu.Diving) {
                Patches.wing.Modify();
            }
            else
            {
                Patches.wing.Restore();
            }
            if (Config.ExtraMenu.Tutorial) {
                Patches.tutorial.Modify();
            }
            else
            {
                Patches.tutorial.Restore();
            }
            if (Config.ExtraMenu.Cost) {
                Patches.cost.Modify();
            }
            else
            {
                Patches.cost.Restore();
            }
            if (Config.ExtraMenu.Red) {
                Patches.red.Modify();
            }
            else
            {
                Patches.red.Restore();
            }
            if (Config.ExtraMenu.JetS) {
                Patches.jets.Modify();
            }
            else
            {
                Patches.jets.Restore();
            }
            if (Config.ExtraMenu.JetJ) {
                Patches.jetj.Modify();
            }
            else
            {
                Patches.jetj.Restore();
            }
        }
    }

auto Input_get_touchCount = (int (*)())(Class_Input_get_touchCount);
if (Input_get_touchCount() > 0)
{
    auto Input_GetTouch = (Touch(*)(uintptr_t, int))(Class_Input_GetTouch);
    auto Input_get_mousePosition = (Vector3(*)(uintptr_t))(Class_Input_get_mousePosition);

    Touch t = Input_GetTouch(Config.ImGuiMenu.thiz, 0);
    Vector3 mp = Input_get_mousePosition(Config.ImGuiMenu.thiz);

    

    float mx = mp.x;
    float my = (float)get_height() - mp.y;

    switch (t.m_Phase)
    {
    case TouchPhase::Began:
    case TouchPhase::Stationary:
        io->MouseDown[0] = true;
        io->MousePos     = ImVec2(mx, my);
        break;

    case TouchPhase::Moved:
        io->MouseDown[0] = true;
        io->MousePos     = ImVec2(mx, my);
        break;

    case TouchPhase::Ended:
    case TouchPhase::Canceled:
        io->MouseDown[0]             = false;
        Config.ImGuiMenu.clearMousePos = true;
        break;

    default:
        break;
    }
}
else
{
    

    if (Config.ImGuiMenu.clearMousePos)
    {
        io->MousePos               = ImVec2(-FLT_MAX, -FLT_MAX);
        Config.ImGuiMenu.clearMousePos = false;
    }
    io->MouseDown[0] = false;
}

    ImGui::EndFrame();
    ImGui::Render();

    if (g_HideFromRecord) {
        EGLContext gameCtx = eglGetCurrentContext();
        bool ok = ZEL_Render(
            ImGui::GetDrawData(),
            dpy,
            surface,
            gameCtx,
            (android::HideRecAImGui::SwapBuffersFn)old_eglSwapBuffers);
        if (!ok) {
            // surface failed para bumalik ui
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        }
    } else {
        ZEL_Shutdown();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    }
    return old_eglSwapBuffers(dpy, surface);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    return old_eglSwapBuffers(dpy, surface);
}

static void* TamperWatcher(void*) {
    char model[64]    = {};
    char android[16]  = {};
    char device_id[64]= {};

    {
        char _pk0[32], _pk1[32], _pk2[32], _pk3[32];
        PanelConfig::GetPropKeyModel(_pk0, sizeof(_pk0));
        PanelConfig::GetPropKeyRelease(_pk1, sizeof(_pk1));
        PanelConfig::GetPropKeySerial(_pk2, sizeof(_pk2));
        PanelConfig::GetPropKeyBootSerial(_pk3, sizeof(_pk3));
        __system_property_get(_pk0, model);
        __system_property_get(_pk1, android);
        __system_property_get(_pk2, device_id);
        if (!device_id[0]) __system_property_get(_pk3, device_id);
        memset(_pk0, 0, sizeof(_pk0));
        memset(_pk1, 0, sizeof(_pk1));
        memset(_pk2, 0, sizeof(_pk2));
        memset(_pk3, 0, sizeof(_pk3));
    }
    if (!device_id[0]) strncpy(device_id, "unknown", sizeof(device_id) - 1);

    int watcherFailures = 0;
    for (int i = 0; i < 240; ++i) {
        usleep(10000000);
        if (IntegrityGuard::ig_is_shutting_down()) break;
        if (IntegrityGuard::ig_tamper_detected()) {
            watcherFailures++;
            if (watcherFailures < 3) continue;
            TelegramReporter::Dispatch(
                "SSL/DNS redirect hook detected",
                "TamperWatcher",
                model,
                device_id,
                "1.6.57",
                android,
                "arm64-v8a",
                "Login / Network layer",
                "Session invalidated"
            );
            break;
        } else {
            if (watcherFailures > 0) watcherFailures--;
        }
    }
    return nullptr;
}

void Notario_Thread() {
    {
        std::string _anogs = PanelConfig::GetAnogsLib();
        while (!m_Anogs) {
            m_Anogs = Tools::GetBaseAddress(_anogs.c_str());
            sleep(1);
        }
        // Bypass Here
        StrGuard::zero_string(_anogs);
    }

    {
        std::string _unity = PanelConfig::GetUnityLib();
        while (!m_unity) {
            m_unity = Tools::GetBaseAddress(_unity.c_str());
            sleep(1);
        }

        sleep(2);
        std::thread(BackgroundSaveThread).detach();
        std::thread(Skins_Thread).detach();
        sleep(15);
        NotaFeats();

        LoadFavoritesFromFile();

        auto swapBuffers = ((uintptr_t) DobbySymbolResolver(_unity.c_str(), OBFUSCATE("eglSwapBuffers")));
        StrGuard::zero_string(_unity);
        KittyMemory::ProtectAddr((void *)swapBuffers, sizeof(swapBuffers), PROT_READ | PROT_WRITE | PROT_EXEC);
        DobbyHook((void *) swapBuffers, (void *) hook_eglSwapBuffers, (void **) &old_eglSwapBuffers);
    }
}


JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM *vm, void *reserved) {
    VM = vm;
    ZEL_SetVM(vm);
    IntegrityGuard::ig_seal_shutdown(false);
    IntegrityGuard::ig_commit_auth(false);
    IntegrityGuard::ig_commit_valid(false);
    IntegrityGuard::ig_commit_session(false);
    IntegrityGuard::ig_start_periodic();
    std::thread(Notario_Thread).detach();

    pthread_t wid;
    pthread_create(&wid, nullptr, TamperWatcher, nullptr);
    pthread_detach(wid);
    return JNI_VERSION_1_6;
}
