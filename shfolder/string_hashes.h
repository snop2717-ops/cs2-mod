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
    inline uint64_t lb_enable_lights = fnv1a_64("lb_enable_lights");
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
    inline uint64_t env_cubemap_fog = fnv1a_64("env_cubemap_fog");
    inline uint64_t env_fog_controller = fnv1a_64("env_fog_controller");
    inline uint64_t env_wind = fnv1a_64("env_wind");
    inline uint64_t cs_player_controller = fnv1a_64("cs_player_controller");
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
    inline std::vector<uint64_t> kWeaponModels = {
        fnv1a_64("none"), // none
        fnv1a_64("weapons/models/ak47/weapon_rif_ak47.vmdl"),
        fnv1a_64("weapons/models/aug/weapon_rif_aug.vmdl"),
        fnv1a_64("weapons/models/awp/weapon_snip_awp.vmdl"),
        fnv1a_64("weapons/models/bizon/weapon_smg_bizon.vmdl"),
        fnv1a_64("weapons/models/cz75a/weapon_pist_cz75a.vmdl"),
        fnv1a_64("weapons/models/deagle/weapon_pist_deagle.vmdl"),
        fnv1a_64("weapons/models/elite/weapon_pist_elite.vmdl"),
        fnv1a_64("weapons/models/famas/weapon_rif_famas.vmdl"),
        fnv1a_64("weapons/models/fiveseven/weapon_pist_fiveseven.vmdl"),
        fnv1a_64("weapons/models/g3sg1/weapon_snip_g3sg1.vmdl"),
        fnv1a_64("weapons/models/galilar/weapon_rif_galilar.vmdl"),
        fnv1a_64("weapons/models/glock18/weapon_pist_glock18.vmdl"),
        fnv1a_64("weapons/models/grenade/weapon_grenade.vmdl"),
        fnv1a_64("weapons/models/healthshot/weapon_healthshot.vmdl"),
        fnv1a_64("weapons/models/hkp2000/weapon_pist_hkp2000.vmdl"),
        fnv1a_64("weapons/models/m249/weapon_mach_m249.vmdl"),
        fnv1a_64("weapons/models/m4a1_silencer/weapon_rif_m4a1_silencer.vmdl"),
        fnv1a_64("weapons/models/m4a4/weapon_rif_m4a4.vmdl"),
        fnv1a_64("weapons/models/mac10/weapon_smg_mac10.vmdl"),
        fnv1a_64("weapons/models/mag7/weapon_shotgun_mag7.vmdl"),
        fnv1a_64("weapons/models/mp5sd/weapon_smg_mp5sd.vmdl"),
        fnv1a_64("weapons/models/mp7/weapon_smg_mp7.vmdl"),
        fnv1a_64("weapons/models/mp9/weapon_smg_mp9.vmdl"),
        fnv1a_64("weapons/models/negev/weapon_mach_negev.vmdl"),
        fnv1a_64("weapons/models/nova/weapon_shotgun_nova.vmdl"),
        fnv1a_64("weapons/models/p250/weapon_pist_p250.vmdl"),
        fnv1a_64("weapons/models/p90/weapon_smg_p90.vmdl"),
        fnv1a_64("weapons/models/revolver/weapon_pist_revolver.vmdl"),
        fnv1a_64("weapons/models/sawedoff/weapon_shotgun_sawedoff.vmdl"),
        fnv1a_64("weapons/models/scar20/weapon_snip_scar20.vmdl"),
        fnv1a_64("weapons/models/sg556/weapon_rif_sg556.vmdl"),
        fnv1a_64("weapons/models/ssg08/weapon_snip_ssg08.vmdl"),
        fnv1a_64("weapons/models/taser/weapon_taser.vmdl"),
        fnv1a_64("weapons/models/tec9/weapon_pist_tec9.vmdl"),
        fnv1a_64("weapons/models/ump45/weapon_smg_ump45.vmdl"),
        fnv1a_64("weapons/models/usp_silencer/weapon_pist_usp_silencer.vmdl"),
        fnv1a_64("weapons/models/xm1014/weapon_shotgun_xm1014.vmdl")
    };

    inline uint64_t Galaxy1 = fnv1a_64("Galaxy 1");
    inline uint64_t Galaxy2 = fnv1a_64("Galaxy 2");
    inline uint64_t Galaxy3 = fnv1a_64("Galaxy 3");
    inline uint64_t Hell = fnv1a_64("Hell");
    inline uint64_t RGB = fnv1a_64("RGB");

    inline uint64_t particles_snow = fnv1a_64("particles/snow.vpcf");

    inline uint64_t Retro = fnv1a_64("Retro");
    inline uint64_t Bloom = fnv1a_64("Bloom");
    inline uint64_t Deepdream = fnv1a_64("Deepdream");
    inline uint64_t Posterize = fnv1a_64("Posterize");
    inline uint64_t CRT = fnv1a_64("CRT");
    inline uint64_t Extrapolation = fnv1a_64("Extrapolation");
    inline uint64_t MotionBlur = fnv1a_64("MotionBlur");
    inline uint64_t LumaSharp = fnv1a_64("Luma Sharp");
    inline uint64_t RCAS = fnv1a_64("RCAS");
    inline uint64_t Temperature = fnv1a_64("Temperature");
}