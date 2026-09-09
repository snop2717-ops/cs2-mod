#include "pch.h"

unsigned __int64 __fastcall hooks::hkSolveTOIBodies(__int64 a1, __int64 a2, __int64 a3)
{
    return config::graphics::enablephysics ? SolveTOIBodies(a1, a2, a3) : 0;
}

__int64 __fastcall hooks::hkPhysicsSolve(__int64 a1, __int64 a2, char a3, __int64 a4)
{
    return config::graphics::enablephysics ? PhysicsSolve(a1, a2, a3, a4) : 0;
}