#pragma once
#include "pch.h"

inline uintptr_t fnv1a_64(const char* str)
{
    uint64_t hash = 14695981039346656037ull;
    while (*str)
    {
        hash ^= static_cast<uint8_t>(*str++);
        hash *= 1099511628211ull;
    }
    return hash;
}

namespace string_hashes
{
    // ConVars
    inline uint64_t r_csgo_postprocess_enable = fnv1a_64("r_csgo_postprocess_enable");
    inline uint64_t r_csgo_water_effects = fnv1a_64("r_csgo_water_effects");
    inline uint64_t fog_override_enable = fnv1a_64("fog_override_enable");
    inline uint64_t fog_override_start = fnv1a_64("fog_override_start");
    inline uint64_t fog_override_exponent = fnv1a_64("fog_override_exponent");
    inline uint64_t fog_override_end = fnv1a_64("fog_override_end");
    inline uint64_t fog_override = fnv1a_64("fog_override");
    inline uint64_t fog_color = fnv1a_64("fog_color");
    inline uint64_t mat_tonemap_force_scale = fnv1a_64("mat_tonemap_force_scale");
    inline uint64_t fog_override_max_density = fnv1a_64("fog_override_max_density");
    inline uint64_t r_directlighting = fnv1a_64("r_directlighting");
    inline uint64_t snd_toolvolume = fnv1a_64("snd_toolvolume");
    inline uint64_t fog_hdrcolorscale = fnv1a_64("fog_hdrcolorscale");
    inline uint64_t r_indirectlighting = fnv1a_64("r_indirectlighting");
    inline uint64_t r_render_hair = fnv1a_64("r_render_hair");
    inline uint64_t lb_enable_sunlight = fnv1a_64("lb_enable_sunlight");
    inline uint64_t sc_clutter_enable = fnv1a_64("sc_clutter_enable");
    inline uint64_t morphing_enabled = fnv1a_64("morphing_enabled");
    // Entities
    inline uint64_t env_sky = fnv1a_64("env_sky");
    inline uint64_t env_player_visibility = fnv1a_64("env_player_visibility");
    inline uint64_t env_gradient_fog = fnv1a_64("env_gradient_fog");
    // bullets
    inline uint64_t weapon_tracers_assrifle = fnv1a_64("particles/weapons/cs_weapon_fx/weapon_tracers_assrifle.vpcf");
    inline uint64_t weapon_tracers_pistol = fnv1a_64("particles/weapons/cs_weapon_fx/weapon_tracers_pistol.vpcf");
    inline uint64_t weapon_tracers_smg = fnv1a_64("particles/weapons/cs_weapon_fx/weapon_tracers_smg.vpcf");
    inline uint64_t weapon_tracers_rifle_ssg = fnv1a_64("particles/weapons/cs_weapon_fx/weapon_tracers_rifle_ssg.vpcf");
    inline uint64_t weapon_tracers_rifle = fnv1a_64("particles/weapons/cs_weapon_fx/weapon_tracers_rifle.vpcf");
    inline uint64_t weapon_tracers_mach = fnv1a_64("particles/weapons/cs_weapon_fx/weapon_tracers_mach.vpcf");
    inline uint64_t weapon_tracers_shot = fnv1a_64("particles/weapons/cs_weapon_fx/weapon_tracers_shot.vpcf");

    inline std::vector<uint64_t> kAgents = {
        fnv1a_64("None")

    };

    inline uint64_t Retro = fnv1a_64("Retro");
    inline uint64_t Bloom = fnv1a_64("Bloom");
    inline uint64_t Deepdream = fnv1a_64("Deepdream");
    inline uint64_t Posterize = fnv1a_64("Posterize");
    inline uint64_t CRT = fnv1a_64("CRT");
    inline uint64_t EdgeDetection = fnv1a_64("Edge Detection");

}