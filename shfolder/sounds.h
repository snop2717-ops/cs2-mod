#pragma once
#include "pch.h"

inline void UpdateAllSounds()
{
    auto base = cs2_sdk::offsets::soundsystemBase + 0x64D0D0;
    auto index = *reinterpret_cast<int*>(cs2_sdk::offsets::soundsystemBase + 0x546738);
    auto soundsystemstruct = base + (0xA30 * index);
    if (soundsystemstruct)
    {
        hooks::setsndmixer("footsteps", "vol", config::sound::footsteps_volume, soundsystemstruct);
        hooks::setsndmixer("ambient", "vol", config::sound::ambient_volume, soundsystemstruct);
        hooks::setsndmixer("weapons", "vol", config::sound::weapons_volume, soundsystemstruct);
        hooks::setsndmixer("weaponsdistant", "vol", config::sound::weaponsdistant_volume, soundsystemstruct);
    }
}