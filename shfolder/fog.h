#pragma once
#include "pch.h"

inline void UpdateFogs()
{
    __try
    {
        for (int i = 1; i <= 10000; i++)
        {
            auto ent = GetBaseEntity(i);
            if (!ent)
                continue;
            char* classname = read_classname(ent);
            if (!classname)
                continue;

            uint64_t hash = fnv1a_64(classname);
            if (!hash)
                continue;

            if (hash == string_hashes::env_player_visibility)
            {
                *(bool*)(ent + cs2_dumper::schemas::client_dll::C_PlayerVisibility::m_bIsEnabled) = config::graphics::fog_player;
                *(float*)(ent + cs2_dumper::schemas::client_dll::C_PlayerVisibility::m_flFogMaxDensityMultiplier) = config::graphics::fog_density * 10.f;
                *(float*)(ent + cs2_dumper::schemas::client_dll::C_PlayerVisibility::m_flFogDistanceMultiplier) = 1.f;
                *(float*)(ent + cs2_dumper::schemas::client_dll::C_PlayerVisibility::m_flVisibilityStrength) = 0;
                hooks::PostDataUpdate(ent, 1);
            }
            if (hash == string_hashes::env_gradient_fog)
            {
                *(bool*)(ent + cs2_dumper::schemas::client_dll::C_GradientFog::m_bIsEnabled) = config::graphics::fog_enable;
                *(bool*)(ent + cs2_dumper::schemas::client_dll::C_GradientFog::m_bHeightFogEnabled) = false;
                *(bool*)(ent + cs2_dumper::schemas::client_dll::C_GradientFog::m_flFogFalloffExponent) = 1;
                *(float*)(ent + cs2_dumper::schemas::client_dll::C_GradientFog::m_flFarZ) = -1;
                *(bool*)(ent + cs2_dumper::schemas::client_dll::C_GradientFog::m_bGradientFogNeedsTextures) = false;
                *(float*)(ent + cs2_dumper::schemas::client_dll::C_GradientFog::m_flFogStrength) = config::graphics::fog_density;
                *(float*)(ent + cs2_dumper::schemas::client_dll::C_GradientFog::m_flFogStartDistance) = config::graphics::fog_start;
                *(float*)(ent + cs2_dumper::schemas::client_dll::C_GradientFog::m_flFogEndDistance) = config::graphics::fog_end;
                *(float*)(ent + cs2_dumper::schemas::client_dll::C_GradientFog::m_flFogMaxOpacity) = config::graphics::fog_density;
                *(Color*)(ent + cs2_dumper::schemas::client_dll::C_GradientFog::m_fogColor) = { (uint8_t)((float)config::graphics::fog_color.x * 255.f), (uint8_t)((float)config::graphics::fog_color.y * 255.f), (uint8_t)((float)config::graphics::fog_color.z * 255.f), 255 };
                hooks::PostDataUpdate(ent, 1);
            }
            if (hash == string_hashes::env_wind)
            {
                uintptr_t& windshared = *(uintptr_t*)(ent + cs2_dumper::schemas::client_dll::C_EnvWind::m_EnvWindShared);
                *(float*)(windshared + cs2_dumper::schemas::client_dll::C_EnvWindShared::m_flInitialWindSpeed) = 1000;
                *(float*)(windshared + cs2_dumper::schemas::client_dll::C_EnvWindShared::m_iMaxWind) = 1000;
                *(float*)(windshared + cs2_dumper::schemas::client_dll::C_EnvWindShared::m_flInitialWindSpeed) = 1000;
                std::println("a");
            }
        }
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
    }
}