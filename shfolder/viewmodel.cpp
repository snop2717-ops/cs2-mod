#include "pch.h"

using namespace cs2_sdk;

void __fastcall hooks::hkGetViewModelOffset(__int64 a1, Vector* viewmodelOffsets, float* viewmodelFov)
{
    GetViewModelOffset(a1, viewmodelOffsets, viewmodelFov);
    viewmodelOffsets->y = config::gameplay::viewmodel::distance;
    *viewmodelFov = (90.0f + config::gameplay::viewmodel::fov) - Currentfov;
    viewmodelOffsets->z -= config::gameplay::viewmodel::down;
}

bool __fastcall hooks::hkCalcViewModel(__int64 a1, Vector* position, Vector* rotation)
{
    Vector oldpos = *position;

    bool result = CalcViewModel(a1, position, rotation);

    if (config::gameplay::viewmodel::disablesway)
    {
        position->x = oldpos.x;
        position->y = oldpos.y;
        position->z = oldpos.z;
    }
    return result;
}