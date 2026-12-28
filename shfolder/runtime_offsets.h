#pragma once
#include "pch.h"

namespace runtime_cs2_dumper
{
    namespace C_BaseEntity
    {
        inline uintptr_t m_lifeState = 0;
        inline uintptr_t m_pGameSceneNode = 0;
        inline uintptr_t m_nSubclassID = 0;
        inline uintptr_t m_fFlags = 0;
        inline uintptr_t m_vecAbsVelocity = 0;
        inline uintptr_t m_vecBaseVelocity = 0;
        inline uintptr_t m_flCreateTime = 0;
        inline uintptr_t m_nCreationTick = 0;
    }
    namespace CGameSceneNode
    {
        inline uintptr_t m_vecAbsOrigin = 0;
    }
    namespace C_BaseModelEntity
    {
        inline uintptr_t m_vecViewOffset = 0;
    }
    namespace C_CSPlayerPawnBase
    {
        inline uintptr_t m_pClippingWeapon = 0;
        inline uintptr_t m_angEyeAngles = 0;
    }
    namespace C_BaseCSGrenade
    {
        inline uintptr_t m_flThrowStrength = 0;
    }
    namespace C_CSPlayerPawn
    {
        inline uintptr_t m_bLeftHanded = 0;
        inline uintptr_t m_bNeedToReApplyGloves = 0;
        inline uintptr_t m_EconGloves = 0;
        inline uintptr_t m_bIsScoped = 0;
        inline uintptr_t m_flViewmodelFOV = 0;
    }
    namespace C_BasePlayerPawn
    {
        inline uintptr_t m_vOldOrigin = 0;
        inline uintptr_t m_pWeaponServices = 0;
        inline uintptr_t m_hController = 0;
    }
    namespace CPlayer_WeaponServices
    {
        inline uintptr_t m_hMyWeapons = 0;
        inline uintptr_t m_hActiveWeapon = 0;
    }
    namespace CSkeletonInstance
    {
        inline uintptr_t m_modelState = 0;
    }
    namespace CModelState
    {
        inline uintptr_t m_ModelName = 0;
    }
    namespace C_EconItemView
    {
        inline uintptr_t m_iItemDefinitionIndex = 0;
        inline uintptr_t m_bDisallowSOC = 0;
        inline uintptr_t m_bRestoreCustomMaterialAfterPrecache = 0;
        inline uintptr_t m_iItemIDHigh = 0;
        inline uintptr_t m_iItemIDLow = 0;
        inline uintptr_t m_iAccountID = 0;
        inline uintptr_t m_iItemID = 0;
        inline uintptr_t m_bInitialized = 0;
        inline uintptr_t m_iInventoryPosition = 0;
    }
    namespace C_EconEntity
    {
        inline uintptr_t m_AttributeManager = 0;
        inline uintptr_t m_nFallbackPaintKit = 0;
        inline uintptr_t m_flFallbackWear = 0; 
        inline uintptr_t m_nFallbackSeed = 0;
        inline uintptr_t m_nFallbackStatTrak = 0;
    }
    namespace C_AttributeContainer
    {
        inline uintptr_t m_Item = 0;
    }
    namespace C_EnvSky
    {
        inline uintptr_t m_vTintColor = 0;
        inline uintptr_t m_vTintColorLightingOnly = 0;
        inline uintptr_t m_bEnabled = 0;
        inline uintptr_t m_flFogMaxEnd = 0;
        inline uintptr_t m_flFogMaxStart = 0;
        inline uintptr_t m_flFogMinEnd = 0;
        inline uintptr_t m_flFogMinStart = 0;
        inline uintptr_t m_nFogType = 0;
    }
    namespace C_PlayerVisibility
    {
        inline uintptr_t m_bIsEnabled = 0;
        inline uintptr_t m_flFogMaxDensityMultiplier = 0;
        inline uintptr_t m_flFogDistanceMultiplier = 0;
        inline uintptr_t m_flVisibilityStrength = 0;
    }
    namespace C_EnvCubemapFog
    {
        inline uintptr_t m_bActive = 0;
    }
    namespace C_GradientFog
    {
        inline uintptr_t m_bIsEnabled = 0;
        inline uintptr_t m_bHeightFogEnabled = 0;
        inline uintptr_t m_flFogFalloffExponent = 0;
        inline uintptr_t m_flFarZ = 0;
        inline uintptr_t m_bGradientFogNeedsTextures = 0;
        inline uintptr_t m_flFogStrength = 0;
        inline uintptr_t m_flFogStartDistance = 0;
        inline uintptr_t m_flFogEndDistance = 0;
        inline uintptr_t m_flFogMaxOpacity = 0;
        inline uintptr_t m_fogColor = 0;
    }
    namespace C_CSGameRules
    {
        inline uintptr_t m_bFreezePeriod = 0;
    }
    namespace CEntityInstance
    {
        inline uintptr_t m_pEntity = 0;
    }
    namespace CEntityIdentity
    {
        inline uintptr_t m_designerName = 0;
    }
    namespace CCSPlayerController
    {
        inline uintptr_t m_iPing = 0;
    }

    inline void init()
    {
        C_CSGameRules::m_bFreezePeriod = GetOffset("client.dll", "C_CSGameRules", "m_bFreezePeriod");
        CEntityInstance::m_pEntity = GetOffset("client.dll", "CEntityInstance", "m_pEntity");
        CEntityIdentity::m_designerName = GetOffset("client.dll", "CEntityIdentity", "m_designerName");
        CCSPlayerController::m_iPing = GetOffset("client.dll", "CCSPlayerController", "m_iPing");

        C_CSPlayerPawn::m_bLeftHanded = GetOffset("client.dll", "C_CSPlayerPawn", "m_bLeftHanded");
        C_CSPlayerPawn::m_bNeedToReApplyGloves = GetOffset("client.dll", "C_CSPlayerPawn", "m_bNeedToReApplyGloves");
        C_CSPlayerPawn::m_EconGloves = GetOffset("client.dll", "C_CSPlayerPawn", "m_EconGloves");
        C_CSPlayerPawn::m_bIsScoped = GetOffset("client.dll", "C_CSPlayerPawn", "m_bIsScoped");
        C_CSPlayerPawn::m_flViewmodelFOV = GetOffset("client.dll", "C_CSPlayerPawn", "m_flViewmodelFOV");

        C_CSPlayerPawnBase::m_pClippingWeapon = GetOffset("client.dll", "C_CSPlayerPawnBase", "m_pClippingWeapon");
        C_CSPlayerPawnBase::m_angEyeAngles = GetOffset("client.dll", "C_CSPlayerPawnBase", "m_angEyeAngles");
        C_BaseCSGrenade::m_flThrowStrength = GetOffset("client.dll", "C_BaseCSGrenade", "m_flThrowStrength");

        CPlayer_WeaponServices::m_hMyWeapons = GetOffset("client.dll", "CPlayer_WeaponServices", "m_hMyWeapons");
        CPlayer_WeaponServices::m_hActiveWeapon = GetOffset("client.dll", "CPlayer_WeaponServices", "m_hActiveWeapon");

        CModelState::m_ModelName = GetOffset("client.dll", "CModelState", "m_ModelName");
        C_BaseEntity::m_pGameSceneNode = GetOffset("client.dll", "C_BaseEntity", "m_pGameSceneNode");
        C_BaseEntity::m_vecAbsVelocity = GetOffset("client.dll", "C_BaseEntity", "m_vecAbsVelocity");
        C_BaseEntity::m_vecBaseVelocity = GetOffset("client.dll", "C_BaseEntity", "m_vecBaseVelocity");
        C_BaseEntity::m_flCreateTime = GetOffset("client.dll", "C_BaseEntity", "m_flCreateTime");
        C_BaseEntity::m_nCreationTick = GetOffset("client.dll", "C_BaseEntity", "m_nCreationTick");
        CGameSceneNode::m_vecAbsOrigin = GetOffset("client.dll", "CGameSceneNode", "m_vecAbsOrigin");
        C_BaseModelEntity::m_vecViewOffset = GetOffset("client.dll", "C_BaseModelEntity", "m_vecViewOffset");
        CSkeletonInstance::m_modelState = GetOffset("client.dll", "CSkeletonInstance", "m_modelState");

        C_BaseEntity::m_lifeState = GetOffset("client.dll", "C_BaseEntity", "m_lifeState");
        C_BaseEntity::m_nSubclassID = GetOffset("client.dll", "C_BaseEntity", "m_nSubclassID");
        C_BaseEntity::m_fFlags = GetOffset("client.dll", "C_BaseEntity", "m_fFlags");

        C_EconItemView::m_iItemDefinitionIndex = GetOffset("client.dll", "C_EconItemView", "m_iItemDefinitionIndex");
        C_EconItemView::m_bDisallowSOC = GetOffset("client.dll", "C_EconItemView", "m_bDisallowSOC");
        C_EconItemView::m_bRestoreCustomMaterialAfterPrecache = GetOffset("client.dll", "C_EconItemView", "m_bRestoreCustomMaterialAfterPrecache");
        C_EconItemView::m_iItemIDHigh = GetOffset("client.dll", "C_EconItemView", "m_iItemIDHigh");
        C_EconItemView::m_iItemIDLow = GetOffset("client.dll", "C_EconItemView", "m_iItemIDLow");
        C_EconItemView::m_iAccountID = GetOffset("client.dll", "C_EconItemView", "m_iAccountID");
        C_EconItemView::m_iItemID = GetOffset("client.dll", "C_EconItemView", "m_iItemID");
        C_EconItemView::m_bInitialized = GetOffset("client.dll", "C_EconItemView", "m_bInitialized");
        C_EconItemView::m_iInventoryPosition = GetOffset("client.dll", "C_EconItemView", "m_iInventoryPosition");

        C_EconEntity::m_AttributeManager = GetOffset("client.dll", "C_EconEntity", "m_AttributeManager");
        C_EconEntity::m_nFallbackPaintKit = GetOffset("client.dll", "C_EconEntity", "m_nFallbackPaintKit");
        C_EconEntity::m_nFallbackSeed = GetOffset("client.dll", "C_EconEntity", "m_nFallbackSeed");
        C_EconEntity::m_nFallbackStatTrak = GetOffset("client.dll", "C_EconEntity", "m_nFallbackStatTrak");
        C_EconEntity::m_flFallbackWear = GetOffset("client.dll", "C_EconEntity", "m_flFallbackWear");
        
        C_BasePlayerPawn::m_pWeaponServices = GetOffset("client.dll", "C_BasePlayerPawn", "m_pWeaponServices");
        C_BasePlayerPawn::m_vOldOrigin = GetOffset("client.dll", "C_BasePlayerPawn", "m_vOldOrigin");
        C_BasePlayerPawn::m_hController = GetOffset("client.dll", "C_BasePlayerPawn", "m_hController");

        C_AttributeContainer::m_Item = GetOffset("client.dll", "C_AttributeContainer", "m_Item");

        // C_EnvSky
        C_EnvSky::m_vTintColor = GetOffset("client.dll", "C_EnvSky", "m_vTintColor");
        C_EnvSky::m_vTintColorLightingOnly = GetOffset("client.dll", "C_EnvSky", "m_vTintColorLightingOnly");
        C_EnvSky::m_bEnabled = GetOffset("client.dll", "C_EnvSky", "m_bEnabled");
        C_EnvSky::m_flFogMaxEnd = GetOffset("client.dll", "C_EnvSky", "m_flFogMaxEnd");
        C_EnvSky::m_flFogMaxStart = GetOffset("client.dll", "C_EnvSky", "m_flFogMaxStart");
        C_EnvSky::m_flFogMinEnd = GetOffset("client.dll", "C_EnvSky", "m_flFogMinEnd");
        C_EnvSky::m_flFogMinStart = GetOffset("client.dll", "C_EnvSky", "m_flFogMinStart");
        C_EnvSky::m_nFogType = GetOffset("client.dll", "C_EnvSky", "m_nFogType");

        // C_PlayerVisibility
        C_PlayerVisibility::m_bIsEnabled = GetOffset("client.dll", "C_PlayerVisibility", "m_bIsEnabled");
        C_PlayerVisibility::m_flFogMaxDensityMultiplier = GetOffset("client.dll", "C_PlayerVisibility", "m_flFogMaxDensityMultiplier");
        C_PlayerVisibility::m_flFogDistanceMultiplier = GetOffset("client.dll", "C_PlayerVisibility", "m_flFogDistanceMultiplier");
        C_PlayerVisibility::m_flVisibilityStrength = GetOffset("client.dll", "C_PlayerVisibility", "m_flVisibilityStrength");

        // C_EnvCubemapFog
        C_EnvCubemapFog::m_bActive = GetOffset("client.dll", "C_EnvCubemapFog", "m_bActive");

        // C_GradientFog
        C_GradientFog::m_bIsEnabled = GetOffset("client.dll", "C_GradientFog", "m_bIsEnabled");
        C_GradientFog::m_bHeightFogEnabled = GetOffset("client.dll", "C_GradientFog", "m_bHeightFogEnabled");
        C_GradientFog::m_flFogFalloffExponent = GetOffset("client.dll", "C_GradientFog", "m_flFogFalloffExponent");
        C_GradientFog::m_flFarZ = GetOffset("client.dll", "C_GradientFog", "m_flFarZ");
        C_GradientFog::m_bGradientFogNeedsTextures = GetOffset("client.dll", "C_GradientFog", "m_bGradientFogNeedsTextures");
        C_GradientFog::m_flFogStrength = GetOffset("client.dll", "C_GradientFog", "m_flFogStrength");
        C_GradientFog::m_flFogStartDistance = GetOffset("client.dll", "C_GradientFog", "m_flFogStartDistance");
        C_GradientFog::m_flFogEndDistance = GetOffset("client.dll", "C_GradientFog", "m_flFogEndDistance");
        C_GradientFog::m_flFogMaxOpacity = GetOffset("client.dll", "C_GradientFog", "m_flFogMaxOpacity");
        C_GradientFog::m_fogColor = GetOffset("client.dll", "C_GradientFog", "m_fogColor");
    }
}
