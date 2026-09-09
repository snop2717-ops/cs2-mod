#include "pch.h"

__int64 __fastcall hooks::hkCreateParticleEffect(
    __int64 a1,
    unsigned int* a2,
    const char* a3,
    int a4,
    __int64 a5,
    __int64 a6,
    __int64 a7,
    int a8)
{
    uint64_t hash = fnv1a_64(a3);
    bool isTracer = hash == string_hashes::weapon_tracers_assrifle || hash == string_hashes ::weapon_tracers_mach || hash == string_hashes::weapon_tracers_pistol || hash == string_hashes ::weapon_tracers_rifle ||
                    hash == string_hashes ::weapon_tracers_rifle_ssg || hash == string_hashes ::weapon_tracers_rifle_ssg || hash == string_hashes ::weapon_tracers_shot || hash == string_hashes ::weapon_tracers_smg;

    if (config::gameplay::selectedbullettracer != 0)
    {
        if (isTracer)
        {
            a3 = kParticles[config::gameplay::selectedbullettracer];
        }
    }

    return CreateParticleEffect(a1, a2, a3, a4, a5, a6, a7, a8);
}

__int64 __fastcall hooks::hkInitParticles(__int64 a1, unsigned int a2, unsigned int a3, __int64 a4, int a5, char a6)
{
    if (!config::graphics::enableparticles)
        return 0;

    return InitParticles(a1, a2, a3, a4, a5, a6);
}
