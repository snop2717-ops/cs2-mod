#pragma once
#include "pch.h"

constexpr uintptr_t fnv1a_64(const char* str)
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
    //ConVars 
    constexpr uint64_t r_csgo_postprocess_enable = fnv1a_64("r_csgo_postprocess_enable");
    constexpr uint64_t r_csgo_water_effects = fnv1a_64("r_csgo_water_effects");
    constexpr uint64_t fog_override_enable = fnv1a_64("fog_override_enable");
    constexpr uint64_t fog_override_start = fnv1a_64("fog_override_start");
    constexpr uint64_t fog_override_exponent = fnv1a_64("fog_override_exponent");
    constexpr uint64_t fog_override_end = fnv1a_64("fog_override_end");
    constexpr uint64_t fog_override = fnv1a_64("fog_override");
    constexpr uint64_t fog_color = fnv1a_64("fog_color");
    constexpr uint64_t mat_tonemap_force_scale = fnv1a_64("mat_tonemap_force_scale");
    constexpr uint64_t fog_override_max_density = fnv1a_64("fog_override_max_density");
    constexpr uint64_t r_directlighting = fnv1a_64("r_directlighting");
    constexpr uint64_t snd_toolvolume = fnv1a_64("snd_toolvolume");
    constexpr uint64_t fog_hdrcolorscale = fnv1a_64("fog_hdrcolorscale");
    constexpr uint64_t r_render_hair = fnv1a_64("r_render_hair");
    constexpr uint64_t lb_enable_sunlight = fnv1a_64("lb_enable_sunlight");
    constexpr uint64_t sc_clutter_enable = fnv1a_64("sc_clutter_enable");
    constexpr uint64_t morphing_enabled = fnv1a_64("morphing_enabled");
    //Entities
    constexpr uint64_t env_sky = fnv1a_64("env_sky");
    constexpr uint64_t env_player_visibility = fnv1a_64("env_player_visibility");
    constexpr uint64_t env_gradient_fog = fnv1a_64("env_gradient_fog");
    //bullets
    constexpr uint64_t weapon_tracers_assrifle = fnv1a_64("particles/weapons/cs_weapon_fx/weapon_tracers_assrifle.vpcf");
    constexpr uint64_t weapon_tracers_pistol = fnv1a_64("particles/weapons/cs_weapon_fx/weapon_tracers_pistol.vpcf");
    constexpr uint64_t weapon_tracers_smg = fnv1a_64("particles/weapons/cs_weapon_fx/weapon_tracers_smg.vpcf");
    constexpr uint64_t weapon_tracers_rifle_ssg = fnv1a_64("particles/weapons/cs_weapon_fx/weapon_tracers_rifle_ssg.vpcf");
    constexpr uint64_t weapon_tracers_rifle = fnv1a_64("particles/weapons/cs_weapon_fx/weapon_tracers_rifle.vpcf");
    constexpr uint64_t weapon_tracers_mach = fnv1a_64("particles/weapons/cs_weapon_fx/weapon_tracers_mach.vpcf");
    constexpr uint64_t weapon_tracers_shot = fnv1a_64("particles/weapons/cs_weapon_fx/weapon_tracers_shot.vpcf");

    constexpr uintptr_t kAgents[] = {
        fnv1a_64("None"),

        fnv1a_64("agents/models/ctm_diver/ctm_diver_varianta.vmdl"),
        fnv1a_64("agents/models/ctm_diver/ctm_diver_variantb.vmdl"),
        fnv1a_64("agents/models/ctm_diver/ctm_diver_variantc.vmdl"),

        fnv1a_64("agents/models/ctm_fbi/ctm_fbi.vmdl"),
        fnv1a_64("agents/models/ctm_fbi/ctm_fbi_varianta.vmdl"),
        fnv1a_64("agents/models/ctm_fbi/ctm_fbi_variantb.vmdl"),
        fnv1a_64("agents/models/ctm_fbi/ctm_fbi_variantc.vmdl"),
        fnv1a_64("agents/models/ctm_fbi/ctm_fbi_variantd.vmdl"),
        fnv1a_64("agents/models/ctm_fbi/ctm_fbi_variante.vmdl"),
        fnv1a_64("agents/models/ctm_fbi/ctm_fbi_variantf.vmdl"),
        fnv1a_64("agents/models/ctm_fbi/ctm_fbi_variantg.vmdl"),
        fnv1a_64("agents/models/ctm_fbi/ctm_fbi_varianth.vmdl"),

        fnv1a_64("agents/models/ctm_gendarmerie/ctm_gendarmerie_varianta.vmdl"),
        fnv1a_64("agents/models/ctm_gendarmerie/ctm_gendarmerie_variantb.vmdl"),
        fnv1a_64("agents/models/ctm_gendarmerie/ctm_gendarmerie_variantc.vmdl"),
        fnv1a_64("agents/models/ctm_gendarmerie/ctm_gendarmerie_variantd.vmdl"),
        fnv1a_64("agents/models/ctm_gendarmerie/ctm_gendarmerie_variante.vmdl"),

        fnv1a_64("agents/models/ctm_st6/ctm_st6_variante.vmdl"),
        fnv1a_64("agents/models/ctm_st6/ctm_st6_variantg.vmdl"),
        fnv1a_64("agents/models/ctm_st6/ctm_st6_varianti.vmdl"),
        fnv1a_64("agents/models/ctm_st6/ctm_st6_variantj.vmdl"),
        fnv1a_64("agents/models/ctm_st6/ctm_st6_variantk.vmdl"),
        fnv1a_64("agents/models/ctm_st6/ctm_st6_variantl.vmdl"),
        fnv1a_64("agents/models/ctm_st6/ctm_st6_variantm.vmdl"),
        fnv1a_64("agents/models/ctm_st6/ctm_st6_variantn.vmdl"),

        fnv1a_64("agents/models/tm_balkan/tm_balkan_variantf.vmdl"),
        fnv1a_64("agents/models/tm_balkan/tm_balkan_variantg.vmdl"),
        fnv1a_64("agents/models/tm_balkan/tm_balkan_varianth.vmdl"),
        fnv1a_64("agents/models/tm_balkan/tm_balkan_varianti.vmdl"),
        fnv1a_64("agents/models/tm_balkan/tm_balkan_variantj.vmdl"),
        fnv1a_64("agents/models/tm_balkan/tm_balkan_variantk.vmdl"),
        fnv1a_64("agents/models/tm_balkan/tm_balkan_variantl.vmdl"),

        fnv1a_64("agents/models/tm_jungle_raider/tm_jungle_raider_varianta.vmdl"),
        fnv1a_64("agents/models/tm_jungle_raider/tm_jungle_raider_variantb2.vmdl"),
        fnv1a_64("agents/models/tm_jungle_raider/tm_jungle_raider_variantb.vmdl"),
        fnv1a_64("agents/models/tm_jungle_raider/tm_jungle_raider_variantc.vmdl"),
        fnv1a_64("agents/models/tm_jungle_raider/tm_jungle_raider_variantd.vmdl"),
        fnv1a_64("agents/models/tm_jungle_raider/tm_jungle_raider_variante.vmdl"),
        fnv1a_64("agents/models/tm_jungle_raider/tm_jungle_raider_variantf2.vmdl"),
        fnv1a_64("agents/models/tm_jungle_raider/tm_jungle_raider_variantf.vmdl"),

        fnv1a_64("agents/models/tm_leet/tm_leet_varianta.vmdl"),
        fnv1a_64("agents/models/tm_leet/tm_leet_variantb.vmdl"),
        fnv1a_64("agents/models/tm_leet/tm_leet_variantc.vmdl"),
        fnv1a_64("agents/models/tm_leet/tm_leet_variantd.vmdl"),
        fnv1a_64("agents/models/tm_leet/tm_leet_variante.vmdl"),
        fnv1a_64("agents/models/tm_leet/tm_leet_variantf.vmdl"),
        fnv1a_64("agents/models/tm_leet/tm_leet_variantg.vmdl"),
        fnv1a_64("agents/models/tm_leet/tm_leet_varianth.vmdl"),
        fnv1a_64("agents/models/tm_leet/tm_leet_varianti.vmdl"),
        fnv1a_64("agents/models/tm_leet/tm_leet_variantj.vmdl"),
        fnv1a_64("agents/models/tm_leet/tm_leet_variantk.vmdl"),

        fnv1a_64("agents/models/tm_phoenix/tm_phoenix.vmdl"),
        fnv1a_64("agents/models/tm_phoenix/tm_phoenix_varianta.vmdl"),
        fnv1a_64("agents/models/tm_phoenix/tm_phoenix_variantb.vmdl"),
        fnv1a_64("agents/models/tm_phoenix/tm_phoenix_variantc.vmdl"),
        fnv1a_64("agents/models/tm_phoenix/tm_phoenix_variantd.vmdl"),
        fnv1a_64("agents/models/tm_phoenix/tm_phoenix_variantf.vmdl"),
        fnv1a_64("agents/models/tm_phoenix/tm_phoenix_variantg.vmdl"),
        fnv1a_64("agents/models/tm_phoenix/tm_phoenix_varianth.vmdl"),
        fnv1a_64("agents/models/tm_phoenix/tm_phoenix_varianti.vmdl"),

        fnv1a_64("agents/models/tm_professional/tm_professional_varf1.vmdl"),
        fnv1a_64("agents/models/tm_professional/tm_professional_varf2.vmdl"),
        fnv1a_64("agents/models/tm_professional/tm_professional_varf3.vmdl"),
        fnv1a_64("agents/models/tm_professional/tm_professional_varf4.vmdl"),
        fnv1a_64("agents/models/tm_professional/tm_professional_varf5.vmdl"),
        fnv1a_64("agents/models/tm_professional/tm_professional_varf.vmdl"),
        fnv1a_64("agents/models/tm_professional/tm_professional_varg.vmdl"),
        fnv1a_64("agents/models/tm_professional/tm_professional_varh.vmdl"),
        fnv1a_64("agents/models/tm_professional/tm_professional_vari.vmdl"),
        fnv1a_64("agents/models/tm_professional/tm_professional_varj.vmdl"),
    };
}