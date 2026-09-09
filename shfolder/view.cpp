#include "pch.h"

void __fastcall hooks::hkOverrideView(__int64 a1, __int64 a2)
{
    OverrideView(a1, a2);

    __try
    {
        uintptr_t pawnHandle = hooks::GetLocalPlayer();
        if (!pawnHandle)
            return;

        cs2_sdk::LifeState_t& lifestate = *reinterpret_cast<cs2_sdk::LifeState_t*>(pawnHandle + cs2_dumper::schemas::client_dll::C_BaseEntity::m_lifeState);

        if (lifestate != cs2_sdk::LifeState_t::LIFE_ALIVE)
            return;

        bool isScoped = *(bool*)(pawnHandle + cs2_dumper::schemas::client_dll::C_CSPlayerPawn::m_bIsScoped);

        if (!isScoped)
        {
            *(float*)(a2 + 1176) = config::gameplay::fov;
        }
        else if (config::gameplay::disablesniperfov)
        {
            *(float*)(a2 + 1176) = config::gameplay::fov;
        }

        Currentfov = *(float*)(a2 + 1176);
        Vector& angle = *(Vector*)(a2 + 1192);
        Vector& angle2 = *(Vector*)(cs2_sdk::offsets::clientBase + cs2_dumper::offsets::client_dll::dwViewAngles);
        viewpunch.x = angle.x - angle2.x;
        viewpunch.y = angle.y - angle2.y;
        viewpunch.z = angle.z - angle2.z;

    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
    }
}
