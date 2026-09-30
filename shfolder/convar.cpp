#include "pch.h"

float empty = 0;

__int64 __fastcall hooks::hkgetconvar(__int64 a1, int a2)
{
    const char* name = **(const char***)((uint64_t)a1 + 0x8);
    if (!name)
        return getconvar(a1, a2);
    std::println("{}", name);
    uint64_t hash = fnv1a_64(name);

    if (hash == string_hashes::r_csgo_postprocess_enable) 
    return (__int64)&config::graphics::enablepostprocessing;

    if (hash == string_hashes::r_csgo_water_effects)
        return (__int64)&config::graphics::enablewaterEffects; 

    return getconvar(a1, a2);
} 
float one = 1;
__int64 __fastcall hooks::hkgetconvar2(__int64 a1, int a2)
{
    const char* name = **(const char***)((uint64_t)a1 + 0x8);
    if (!name)
        return getconvar2(a1, a2);

    uint64_t hash = fnv1a_64(name);

    if (hash == string_hashes::fog_override_enable)
    {
        return (__int64)&config::graphics::fog_enable; 
    }
    if (hash == string_hashes::fog_override_start)
    {
        return (__int64)&config::graphics::fog_start;
    }
    if (hash == string_hashes::fog_override_exponent)
    {
        return (__int64)&one; //always
    }
    if (hash == string_hashes::fog_override_end)
    {
        return (__int64)&config::graphics::fog_end; 
    }
    if (hash == string_hashes::fog_override_max_density)
    {
        return (__int64)&config::graphics::fog_density; 
    }
    
    if (hash == string_hashes::r_directlighting)
    { 
       return (__int64)&config::graphics::enableplayershadows;
    }

    if (hash == string_hashes::r_indirectlighting)
    {
        return (__int64)&config::graphics::enableindirectlighting;
    }

    return getconvar2(a1, a2);
}

__int64 __fastcall hooks::hkgetconvar3(__int64 a1, int a2)
{
    const char* name = **(const char***)((uint64_t)a1 + 0x8);
    if (!name)
        return getconvar3(a1, a2);

    uint64_t hash = fnv1a_64(name);

    if (config::graphics::rain_enable)
    {
        if (hash == string_hashes::snd_toolvolume)
        {
            return (__int64)&config::sound::rain_volume; 
        }
    }

    else
    {
        if (hash == string_hashes::snd_toolvolume)
        {
            return (__int64)&empty; 
        }
    }

    return getconvar3(a1, a2);
}

float empty2 = 1;
__int64 __fastcall hooks::hkgetconvar4(__int64 a1, int a2)
{
    const char* name = **(const char***)((uint64_t)a1 + 0x8);
   if (!name)
        return getconvar4(a1, a2);
    //std::println("{}", name);
    
    uint64_t hash = fnv1a_64(name);

    if (hash == string_hashes::fog_hdrcolorscale)
    {
        return (__int64)&empty2; // fog_hdrcolorscale 1
    }
    if (hash == string_hashes::fog_override)
    {
        return (__int64)&config::graphics::fog_enable; // fog_override
    }

    if (hash == string_hashes::fog_color)
    {
        return (__int64)&config::graphics::fog_color; // fog_color
    }

    if (hash == string_hashes::mat_tonemap_force_scale)
    {
        return (__int64)&config::graphics::m_tonemap;
    }
    if (hash == string_hashes::r_render_hair)
        return (__int64)&config::graphics::enablehair; // r_render_hair
    if (hash == string_hashes::lb_enable_sunlight)
        return (__int64)&config::graphics::enableplayershadows; // sun l                                  
    
        if (hash == string_hashes::sc_clutter_enable)
        return (__int64)&config::graphics::enablehair; // sc_clutter_enable
        
  
    return getconvar4(a1, a2);
}