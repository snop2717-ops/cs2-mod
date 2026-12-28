#include "pch.h"

using namespace cs2_sdk;

void __fastcall hooks::hkGetViewModelOffset(
    __int64 a1,
    Vector* viewmodelOffsets,
    float* viewmodelFov)
{
    GetViewModelOffset(a1, viewmodelOffsets, viewmodelFov);
    __try
    {
        uintptr_t& localPawn = GetLocalPlayerPawn();

        if (!localPawn)
            return;

        cs2_sdk::LifeState_t& lifestate = *(cs2_sdk::LifeState_t*)(localPawn + runtime_cs2_dumper::C_BaseEntity::m_lifeState);
        if (lifestate != cs2_sdk::LifeState_t::LIFE_ALIVE)
            return;

        if (!viewmodelOffsets)
            return;

        if (!viewmodelFov)
            return;
        viewmodelOffsets->x = config::gameplay::viewmodel::x;
        viewmodelOffsets->y = config::gameplay::viewmodel::y;
        viewmodelOffsets->z = config::gameplay::viewmodel::z;
        *viewmodelFov = (90.0f + config::gameplay::viewmodel::fov) - Currentfov;
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
    }
}


bool __fastcall hooks::hkCalcViewModel(
    __int64 a1,
    Vector* position,
    Vector* rotation)
{
    Vector oldpos = *position;

    bool result = CalcViewModel(a1, position, rotation);

    if (!config::gameplay::viewmodel::sway)
    {
        *position = oldpos;
    }

    return result;
}