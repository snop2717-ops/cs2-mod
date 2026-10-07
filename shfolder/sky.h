#pragma once
#include "pch.h"


inline void UpdateSky()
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

            if (hash == string_hashes::env_sky)
            {
                *(Color*)(ent + cs2_dumper::schemas::client_dll::C_EnvSky::m_vTintColor) = { (uint8_t)(config::graphics::skybox_color.x * 255.f), (uint8_t)(config::graphics::skybox_color.y * 255.f), (uint8_t)(config::graphics::skybox_color.z * 255.f), 255 };
                *(Color*)(ent + cs2_dumper::schemas::client_dll::C_EnvSky::m_vTintColorLightingOnly) = { (uint8_t)(config::graphics::skybox_color.x * 255.f), (uint8_t)(config::graphics::skybox_color.y * 255.f), (uint8_t)(config::graphics::skybox_color.z * 255.f), 255 };
              
                *(bool*)(ent + cs2_dumper::schemas::client_dll::C_EnvSky::m_bEnabled) = true;
                if (config::graphics::fog_enable)
                {
                    *(float*)(ent + cs2_dumper::schemas::client_dll::C_EnvSky::m_flFogMaxEnd) = 1;
                    *(float*)(ent + cs2_dumper::schemas::client_dll::C_EnvSky::m_flFogMaxStart) = 0;
                    *(float*)(ent + cs2_dumper::schemas::client_dll::C_EnvSky::m_flFogMinEnd) = 1;
                    *(float*)(ent + cs2_dumper::schemas::client_dll::C_EnvSky::m_flFogMinStart) = 0;
                    *(int32_t*)(ent + cs2_dumper::schemas::client_dll::C_EnvSky::m_nFogType) = 1;
                }

                hooks::PostDataUpdate(ent, 1);
            }
        }
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
    }
}