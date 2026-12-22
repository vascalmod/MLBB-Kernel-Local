#ifndef NAZG_OFFSETS_UPDATED_H
#define NAZG_OFFSETS_UPDATED_H

#include <cstdint>

// Updated compile-time offsets for the standalone build.
// Target: MLBB 2.2.38.1258.1 (package 2.2.38.12583) - source dump: full_dump/dump.cs.
// Drop-in alternative to Offsets.h; the original file is untouched.
//
// Organized by dump class. Each comment points to the declaration in
// full_dump/dump.cs as "dump.cs:<line>  Class.field". Class offsets use the
// ClassSlot RVA reported by this dump: g_Module (libcsharp.so base) + RVA
// yields the Il2CppClass* slot, so they are dump-sourced too.
//
// "read window" entries are byte counts used by the blob readers in
// GameSDK.h; they are not fields in dump.cs. They are recomputed from the
// dump so every field they cover stays in range.

// ---------------------------------------------------------------------------
// Il2Cpp runtime layout (not present in dump.cs)
// ---------------------------------------------------------------------------
constexpr uint64_t Il2CppInternal = 0x10; // il2cpp object header size (first managed field); not in dump.cs
constexpr uint64_t TypeInfo2StaticFields = 0xA8; // il2cpp Il2CppClass->static-fields pointer; not in dump.cs

// ---------------------------------------------------------------------------
// Unity native layout (not present in dump.cs)
// ---------------------------------------------------------------------------
constexpr uint64_t Camera_m_matrix = 0x2DC; // native UnityEngine.Camera cullingMatrix (view-projection); not a managed field in dump.cs

// ---------------------------------------------------------------------------
// Class metadata offsets (ClassSlot RVAs from dump.cs)
// ---------------------------------------------------------------------------
constexpr uint64_t BattleEntity_Class = 0x5582DA0; // dump.cs:497294  ClassSlot libcsharp.so RVA for BattleEntity
constexpr uint64_t BattleManager_Class = 0x556D008; // dump.cs:474476  ClassSlot libcsharp.so RVA for BattleManager
constexpr uint64_t LogicBattleManager_Class = 0x55D33E0; // dump.cs:432603  ClassSlot libcsharp.so RVA for LogicBattleManager
constexpr uint64_t LogicBattleScene_Class = 0x55C0308; // dump.cs:1155173  ClassSlot libcsharp.so RVA for LogicBattleScene
constexpr uint64_t SystemData_Class = 0x55CF738; // dump.cs:365098  ClassSlot libcsharp.so RVA for SystemData

// ---------------------------------------------------------------------------
// Retribution spell chain (dump.cs:481502 ShowSkillData, 426524 SkillRef,
// 422085 CData_Skill_Element, 1192410 ShowSkillBase, 465833 ShowSkillComp.m_Skills)
// ---------------------------------------------------------------------------
constexpr uint64_t ShowSkillComp_m_Skills = 0x30; // dump.cs:465848  ShowSkillComp.m_Skills (Dictionary<uint32, ShowSkillBase>)
constexpr uint64_t ShowSkillBase_m_SkillData = 0x30; // dump.cs:1192433  ShowSkillBase.m_SkillData
constexpr uint64_t ShowSkillBase_m_level = 0x48; // dump.cs:1192441  ShowSkillBase.m_level (skill rank for per-level table values)
constexpr uint64_t ShowSkillData_config = 0x10; // dump.cs:481512  ShowSkillData.config (SkillRef struct, inline)
constexpr uint64_t SkillRef_m_orig = 0x0; // dump.cs:426533  SkillRef.m_orig (CData_Skill_Element*; unboxed inline offset in ShowSkillData)
constexpr uint64_t CData_Skill_Element_m_SkillColdDown = 0xF0; // dump.cs:422123  CData_Skill_Element.m_SkillColdDown (ms)
constexpr uint64_t CData_Skill_Element_m_NeedLevel = 0x50; // dump.cs:422104  CData_Skill_Element.m_NeedLevel (hero level gate, e.g. ult = 4)
constexpr uint64_t CData_Skill_Element_m_Value0 = 0x14C; // dump.cs:422141  CData_Skill_Element.m_Value0 (retri base damage)
constexpr uint64_t CData_Skill_Element_m_Value1 = 0x150; // dump.cs:422142  CData_Skill_Element.m_Value1 (retri per-minute scaling)

// ---------------------------------------------------------------------------
// BattleBridge (dump.cs:481827)
// ---------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// BattleEntity (dump.cs:497287)
// ---------------------------------------------------------------------------
constexpr uint64_t BattleEntity_Instance = 0x0; // dump.cs:497297  BattleEntity.Instance
constexpr uint64_t BattleEntity_m_battleScene = 0x18; // dump.cs:497299  BattleEntity.m_battleScene

// ---------------------------------------------------------------------------
// BattleManager (dump.cs:474469)
// ---------------------------------------------------------------------------
constexpr uint64_t BattleManager_Instance = 0x0; // dump.cs:474479  BattleManager.Instance
constexpr uint64_t BattleManager_m_LocalPlayerShow = 0x48; // dump.cs:474494  BattleManager.m_LocalPlayerShow
constexpr uint64_t BattleManager_m_LocalShowPlayers = 0x50; // dump.cs:474495  BattleManager.m_LocalShowPlayers
constexpr uint64_t BattleManager_m_dicPlayerShow = 0x60; // dump.cs:474497  BattleManager.m_dicPlayerShow
constexpr uint64_t BattleManager_m_ShowPlayers = 0x70; // dump.cs:474499  BattleManager.m_ShowPlayers
constexpr uint64_t BattleManager_m_ShowMonsters = 0x78; // dump.cs:474500  BattleManager.m_ShowMonsters
constexpr uint64_t BattleManager_m_campAFountain = 0x90; // dump.cs:474503  BattleManager.m_campAFountain
constexpr uint64_t BattleManager_m_campBFountain = 0x98; // dump.cs:474504  BattleManager.m_campBFountain
constexpr uint64_t BattleManager__size = 0xA0; // read window; covers fields through dump.cs:474504 (m_campBFountain, 0x98 + 8); value unchanged

// ---------------------------------------------------------------------------
// BattleScene (dump.cs:497447)
// ---------------------------------------------------------------------------
constexpr uint64_t BattleScene_m_camera = 0x88; // dump.cs:497465  BattleScene.m_camera

// ---------------------------------------------------------------------------
// Bullet (dump.cs:1190107)
// ---------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// CData_Hero_Element (dump.cs:418351)
// ---------------------------------------------------------------------------
constexpr uint64_t CData_Hero_Element_m_ID = 0x14; // dump.cs:418363  CData_Hero_Element.m_ID
constexpr uint64_t CData_Hero_Element_m_mName = 0x18; // dump.cs:418364  CData_Hero_Element.m_mName

// ---------------------------------------------------------------------------
// CoolDownData (dump.cs:1167610)
// ---------------------------------------------------------------------------
constexpr uint64_t CoolDownData_iSpellID = 0x10; // dump.cs:1167619  CoolDownData.iSpellID
constexpr uint64_t CoolDownData_uiCoolTime = 0x14; // dump.cs:1167620  CoolDownData.uiCoolTime
constexpr uint64_t CoolDownData_originalMaxCdTime = 0x18; // dump.cs:1167621  CoolDownData.originalMaxCdTime
constexpr uint64_t CoolDownData_uiStartTime = 0x1C; // dump.cs:1167622  CoolDownData.uiStartTime
constexpr uint64_t CoolDownData_m_isCoolDown = 0x20; // dump.cs:1167623  CoolDownData.m_isCoolDown
constexpr uint64_t CoolDownData__size = 0x28; // read window; class fields end at dump.cs:1167624 (0x24 + 4); value unchanged

// ---------------------------------------------------------------------------
// LogicBattleManager (dump.cs:432596)
// ---------------------------------------------------------------------------
constexpr uint64_t LogicBattleManager_Instance = 0x38; // dump.cs:432629  LogicBattleManager.Instance
constexpr uint64_t LogicBattleManager_m_uiFrameTime = 0x13C; // dump.cs:432683  LogicBattleManager.m_uiFrameTime

// ---------------------------------------------------------------------------
// LogicBattleScene (dump.cs:1155166)
// ---------------------------------------------------------------------------
constexpr uint64_t LogicBattleScene_Instance = 0x0; // dump.cs:1155177  LogicBattleScene.Instance
constexpr uint64_t LogicBattleScene_m_WildBornMgr = 0x70; // dump.cs:1155191  LogicBattleScene.m_WildBornMgr

// ---------------------------------------------------------------------------
// LogicWildBornMgr (dump.cs:1142920)
// ---------------------------------------------------------------------------
constexpr uint64_t LogicWildBornMgr_m_lFactoryList = 0x38; // dump.cs:1142934  LogicWildBornMgr.m_lFactoryList

// ---------------------------------------------------------------------------
// PlayerRealRoadInfo (dump.cs:1054613)
// ---------------------------------------------------------------------------
constexpr uint64_t PlayerRealRoadInfo_iRealRoad = 0x10; // dump.cs:1054622  PlayerRealRoadInfo.iRealRoad
constexpr uint64_t PlayerRealRoadInfo_iTotalNum = 0x14; // dump.cs:1054623  PlayerRealRoadInfo.iTotalNum
constexpr uint64_t PlayerRealRoadInfo_iWinNum = 0x18; // dump.cs:1054624  PlayerRealRoadInfo.iWinNum
constexpr uint64_t PlayerRealRoadInfo__size = 0x20; // instance size; last field dump.cs:1054624 (0x18 + 4, 8-aligned); value unchanged

// ---------------------------------------------------------------------------
// RoomData (dump.cs:371985)
// ---------------------------------------------------------------------------
constexpr uint64_t RoomData_lUid = 0x20; // dump.cs:372000  RoomData.lUid
constexpr uint64_t RoomData_bUid = 0x28; // dump.cs:372001  RoomData.bUid
constexpr uint64_t RoomData_iCamp = 0x30; // dump.cs:372002  RoomData.iCamp
constexpr uint64_t RoomData_iPos = 0x34; // dump.cs:372003  RoomData.iPos
constexpr uint64_t RoomData_sName = 0x40; // dump.cs:372005  RoomData._sName (property sName)
constexpr uint64_t RoomData_heroid = 0x4C; // dump.cs:372008  RoomData.heroid
constexpr uint64_t RoomData_heroskin = 0x50; // dump.cs:372009  RoomData.heroskin
constexpr uint64_t RoomData_uiZoneId = 0x60; // dump.cs:372013  RoomData.uiZoneId
constexpr uint64_t RoomData_summonSkillId = 0x64; // dump.cs:372014  RoomData.summonSkillId
constexpr uint64_t RoomData_uiRankLevel = 0x120; // dump.cs:372040  RoomData.uiRankLevel
constexpr uint64_t RoomData_iRoad = 0x138; // dump.cs:372046  RoomData.iRoad
constexpr uint64_t RoomData_iMythPoint = 0x1CC; // dump.cs:372073  RoomData.iMythPoint
constexpr uint64_t RoomData_mapHeroBattleNum = 0x3E8; // dump.cs:372171  RoomData.mapHeroBattleNum
constexpr uint64_t RoomData_vCurSeasonRealRoadInfo = 0x3F0; // dump.cs:372172  RoomData.vCurSeasonRealRoadInfo
constexpr uint64_t RoomData__size = 0x400; // read window; covers fields through dump.cs:372173 (vCultivateRoadShow, 0x3F8); value unchanged

// ---------------------------------------------------------------------------
// ShowCoolDownComp (dump.cs:1180311)
// ---------------------------------------------------------------------------
constexpr uint64_t ShowCoolDownComp__dicCD = 0x18; // dump.cs:1180322  ShowCoolDownComp._dicCD

// ---------------------------------------------------------------------------
// ShowEntity (dump.cs:465763)
// ---------------------------------------------------------------------------
constexpr uint64_t ShowEntity_m_IsSoldier = 0x60; // dump.cs:465785  ShowEntity.IsSoldier (dump field has no m_ prefix)
constexpr uint64_t ShowEntity_IsBuilding = 0x61; // dump.cs:465786  ShowEntity.IsBuilding
constexpr uint64_t ShowEntity_IsTower = 0x62; // dump.cs:465787  ShowEntity.IsTower
constexpr uint64_t ShowEntity_m_iType = 0x78; // dump.cs:465792  ShowEntity.m_iType
constexpr uint64_t ShowEntity_m_EyeRange = 0x80; // dump.cs:465793  ShowEntity.m_EyeRange
constexpr uint64_t ShowEntity_IsPlayer = 0x8B; // dump.cs:465797  ShowEntity.IsPlayer
constexpr uint64_t ShowEntity_heroSummons = 0x8D; // dump.cs:465799  ShowEntity._heroSummons (dump field is _heroSummons)
constexpr uint64_t ShowEntity_IsSummons = 0x91; // dump.cs:465803  ShowEntity.IsSummons
constexpr uint64_t ShowEntity_m_bDeath = 0xCD; // dump.cs:465826  ShowEntity.m_bDeath
constexpr uint64_t ShowEntity_m_EntityCampType = 0xD8; // dump.cs:465830  ShowEntity.m_EntityCampType
constexpr uint64_t ShowEntity_m_EquipComp = 0xE0; // dump.cs:465831  ShowEntity.m_EquipComp
constexpr uint64_t ShowEntity_m_BuffComp = 0xE8; // dump.cs:465832  ShowEntity.m_BuffComp
constexpr uint64_t ShowEntity_m_SkillComp = 0xF0; // dump.cs:465833  ShowEntity.m_SkillComp
constexpr uint64_t ShowEntity_m_ShowCoolDownComp = 0x108; // dump.cs:465836  ShowEntity.m_ShowCoolDownComp
constexpr uint64_t ShowEntity_m_listSummons = 0x170; // dump.cs:465849  ShowEntity.m_listSummons
constexpr uint64_t ShowEntity_m_bCanBeSeenInGrass = 0x18F; // dump.cs:465857  ShowEntity.<m_bCanBeSeenInGrassWithinRange>k__BackingField (backing field)
constexpr uint64_t ShowEntity_m_iGrassId = 0x190; // dump.cs:465858  ShowEntity.m_iGrassId
constexpr uint64_t ShowEntity_m_uGuid = 0x198; // dump.cs:465860  ShowEntity.m_uGuid
constexpr uint64_t ShowEntity_m_ID = 0x19C; // dump.cs:465861  ShowEntity.m_ID
constexpr uint64_t ShowEntity_m_Level = 0x1A0; // dump.cs:465862  ShowEntity.m_Level
constexpr uint64_t ShowEntity_m_Hp = 0x1B4; // dump.cs:465867  ShowEntity.m_Hp
constexpr uint64_t ShowEntity_m_HpMax = 0x1B8; // dump.cs:465868  ShowEntity.m_HpMax
constexpr uint64_t ShowEntity_m_bSelf = 0x258; // dump.cs:465904  ShowEntity.m_bSelf
constexpr uint64_t ShowEntity_m_vCachePosition = 0x29C; // dump.cs:465918  ShowEntity.m_vCachePosition
constexpr uint64_t ShowEntity_m_bUnityMinimapVisible = 0x2B7; // dump.cs:465923  ShowEntity.m_bUnityMinimapVisible
constexpr uint64_t ShowEntity_m_bSameCampType = 0x2B9; // dump.cs:465925  ShowEntity.m_bSameCampType
constexpr uint64_t ShowEntity_bShowEntityLayer = 0x334; // dump.cs:465946  ShowEntity.bShowEntityLayer
constexpr uint64_t ShowEntity_m_skillEyeList = 0x350; // dump.cs:465954  ShowEntity.m_skillEyeList
constexpr uint64_t ShowEntity_m_bRendererVisible = 0x55C; // dump.cs:466047  ShowEntity.m_bRendererVisible
constexpr uint64_t ShowEntity__size = 0x900; // read window covering ShowEntity plus ShowPlayer prefix through 0x8F8; fields end at dump.cs:466176 (0x8E8)

// ---------------------------------------------------------------------------
// ShowPlayer (dump.cs:468344)
// ---------------------------------------------------------------------------
constexpr uint64_t ShowPlayer_m_Config = 0x900; // dump.cs:468359  ShowPlayer.m_Config
constexpr uint64_t ShowPlayer_m_iSummonSkillId = 0x9BC; // dump.cs:468390  ShowPlayer.m_iSummonSkillId
constexpr uint64_t ShowPlayer_m_killNum = 0xA48; // dump.cs:468415  ShowPlayer.m_killNum
constexpr uint64_t ShowPlayer_m_assistNum = 0xA4C; // dump.cs:468416  ShowPlayer.m_assistNum
constexpr uint64_t ShowPlayer_m_KillWildTimes = 0xA8C; // dump.cs:468432  ShowPlayer.m_KillWildTimes
constexpr uint64_t ShowPlayer__size = 0xAA0; // read window; covers fields through dump.cs:468436 (ShowBattleChatOfOnDisConnected, 0xA98)

// ---------------------------------------------------------------------------
// ShowSkillBase (dump.cs:1192410)
// ---------------------------------------------------------------------------
constexpr uint64_t ShowSkillBase_m_skillId = 0x44; // dump.cs:1192440  ShowSkillBase.m_skillId
constexpr uint64_t ShowSkillBase_m_bSingStart = 0x4C; // dump.cs:1192442  ShowSkillBase.m_bSingStart
constexpr uint64_t ShowSkillBase_m_bSingOver = 0x4D; // dump.cs:1192443  ShowSkillBase.m_bSingOver
constexpr uint64_t ShowSkillBase_m_bFinish = 0x4E; // dump.cs:1192444  ShowSkillBase.m_bFinish
constexpr uint64_t ShowSkillBase_singTime = 0x6C; // dump.cs:1192454  ShowSkillBase.singTime

// ---------------------------------------------------------------------------
// ShowSkillComp (dump.cs:1192912)
// ---------------------------------------------------------------------------
constexpr uint64_t ShowSkillComp_m_uCurSkillId = 0x24; // dump.cs:1192926  ShowSkillComp.m_uCurSkillId
constexpr uint64_t ShowSkillComp_curSkill = 0x28; // dump.cs:1192927  ShowSkillComp.curSkill

// ---------------------------------------------------------------------------
// ShowSummons (dump.cs:469903)
// ---------------------------------------------------------------------------
constexpr uint64_t ShowSummons__vecDir = 0x9C8; // dump.cs:469936  ShowSummons._vecDir

// ---------------------------------------------------------------------------
// SystemData (dump.cs:365091)
// ---------------------------------------------------------------------------
constexpr uint64_t SystemData_m_RoomPlayerInfo = 0x360; // dump.cs:365295  SystemData.m_RoomPlayerInfo
constexpr uint64_t SystemData_m_uiID = 0x370; // dump.cs:365297  SystemData.m_uiID

// ---------------------------------------------------------------------------
// UIKeySkill (dump.cs:596470)
// ---------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// WildBasicConf (dump.cs:412963)
// ---------------------------------------------------------------------------
constexpr uint64_t WildBasicConf_m_iMonsterId = 0x2C; // dump.cs:412974  WildBasicConf.m_iMonsterId

// ---------------------------------------------------------------------------
// WildFactory (dump.cs:1146615 - class name is WildFactoryBase)
// ---------------------------------------------------------------------------
constexpr uint64_t WildFactory_m_uProjectId = 0x10; // dump.cs:1146628  WildFactoryBase.m_uProjectId
constexpr uint64_t WildFactory_m_iWaitTime = 0x14; // dump.cs:1146629  WildFactoryBase.m_iWaitTime
constexpr uint64_t WildFactory_m_uStartTime = 0x18; // dump.cs:1146630  WildFactoryBase.m_uStartTime
constexpr uint64_t WildFactory_m_BasicConf = 0x20; // dump.cs:1146631  WildFactoryBase.m_BasicConf
constexpr uint64_t WildFactory_m_vBornPos = 0x30; // dump.cs:1146633  WildFactoryBase.m_vBornPos
constexpr uint64_t WildFactory_m_uMonsterId = 0x7C; // dump.cs:1146641  WildFactoryBase.m_uMonsterId

#endif // NAZG_OFFSETS_UPDATED_H
