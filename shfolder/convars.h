#pragma once
#include "pch.h"
namespace convars
{
    inline uintptr_t fog_density = 0;
    inline uintptr_t fog_exponent = 0;
    inline uintptr_t fog_override_enable = 0;
    inline uintptr_t fog_end = 0;
    inline uintptr_t fog_start = 0;
    inline uintptr_t direct_light = 0;
    inline uintptr_t indirect_light = 0;
    inline uintptr_t fog_override = 0;
    inline uintptr_t fog_color = 0;
    inline uintptr_t fog_hdr = 0;
    inline uintptr_t postprocess_enable = 0;
    inline uintptr_t sv_grenade_trajectory_prac_pipreview = 0;
    inline uintptr_t GetConvarRIP(const char* dll, const char* sig)
    {
        uintptr_t instructionAddr = FindSignature(dll, sig);
        if (!instructionAddr) return 0;
        int32_t offset = *(int32_t*)(instructionAddr + 3);
        return *(uintptr_t*)(instructionAddr + 7 + offset);
    }

    inline void init()
    {
        fog_override_enable = GetConvarRIP("engine2.dll", "48 8B 05 ? ? ? ? 0F 57 D2");
        fog_density = GetConvarRIP("engine2.dll", "48 8B 05 ? ? ? ? F3 0F 11 45 ? F3 0F 10 48 ? 0F 2F D1");
        fog_exponent = GetConvarRIP("engine2.dll", "48 8B 05 ? ? ? ? F3 0F 11 4D");
        fog_end = GetConvarRIP("engine2.dll", "48 8B 05 ? ? ? ? F3 0F 11 45 ? F3 0F 10 48 ? 48 8B 05");
        fog_start = GetConvarRIP("engine2.dll", "48 8B 05 ? ? ? ? F3 0F 10 40 ? 48 8B 05");
        direct_light = GetConvarRIP("engine2.dll", "48 8B 05 ? ? ? ? 83 FA");
        indirect_light = GetConvarRIP("engine2.dll", "48 8B 05 ? ? ? ? 45 8B C5 80 78");
        fog_override = GetConvarRIP("scenesystem.dll", "48 8B 05 ? ? ? ? 41 0F B6 F1");
        fog_color = GetConvarRIP("scenesystem.dll", "48 8B 05 ? ? ? ? F3 0F 10 50 ? F2 0F 10 58 ? 0F 16 DA 0F 11 1A");
        fog_hdr = GetConvarRIP("scenesystem.dll", "48 8B 05 ? ? ? ? B1 ? F3 0F 10 70");
        postprocess_enable = GetConvarRIP("client.dll", "48 8B 05 ? ? ? ? 44 38 70 ? 0F 84 ? ? ? ? 48 8B 05");
        sv_grenade_trajectory_prac_pipreview = GetConvarRIP("client.dll", "48 8B 05 ? ? ? ? 80 78 ? 00 0F 84 ? ? ? ? E8 ? ? ? ? 48 85 C0 0F 84 ? ? ? ? E8");
    }
}