#pragma once
#include "pch.h"

template <typename T>
inline T resolve_rip(uintptr_t instruction, std::ptrdiff_t dispOffset)
{
    auto disp = *reinterpret_cast<int32_t*>(instruction + dispOffset);
    return instruction + dispOffset + sizeof(int32_t) + disp;
}

inline void UpdateAllSounds()
{
    static uintptr_t indexAddr = resolve_rip<uintptr_t>(FindSignature("soundsystem.dll", signatures::GetIndex), 3);
    static uintptr_t arrayBase = resolve_rip<uintptr_t>(FindSignature("soundsystem.dll", signatures::GetBase), 3);

    int index = *reinterpret_cast<int*>(indexAddr);

    auto soundsystemstruct = arrayBase + (0xA30 * index);
    if (soundsystemstruct)
    {
        hooks::setsndmixer("footsteps", "vol", config::sound::footsteps_volume, soundsystemstruct);
        hooks::setsndmixer("ambient", "vol", config::sound::ambient_volume, soundsystemstruct);
        hooks::setsndmixer("weapons", "vol", config::sound::weapons_volume, soundsystemstruct);
        hooks::setsndmixer("weaponsdistant", "vol", config::sound::weaponsdistant_volume, soundsystemstruct);
        hooks::setsndmixer("voip", "vol", config::sound::voice, soundsystemstruct);
    }
}