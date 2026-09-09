#pragma once
#include "pch.h"

namespace cs2_sdk
{
    enum class LifeState_t : uint8_t
    {
        LIFE_ALIVE = 0x0,
        LIFE_DYING = 0x1,
        LIFE_DEAD = 0x2,
        LIFE_RESPAWNABLE = 0x3,
        LIFE_RESPAWNING = 0x4,
        NUM_LIFESTATES = 0x5,
    };
}