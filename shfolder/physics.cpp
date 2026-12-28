#include "pch.h"

__int64 __fastcall hooks::hkPhysicsSolve(__int64 a1, __int64 a2, char a3, __int64 a4)
{
    return config::graphics::enablephysics ? PhysicsSolve(a1, a2, a3, a4) : 0;
}