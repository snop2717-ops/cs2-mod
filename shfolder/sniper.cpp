#include "pch.h"

bool __fastcall hooks::hkCanDrawCrosshair(__int64 a1)
{
    return config::gameplay::customawpscope ? true : CanDrawCrosshair(a1);
}

__int64 __fastcall hooks::hkDrawScope(__int64 a1, void* a2)
{
    return config::gameplay::customawpscope ? 0 : DrawScope(a1, a2);
}

void __fastcall hooks::hkCalcSniperSens(__int64 a1)
{
    CalcSniperSens(a1);
    if (config::gameplay::SniperSensitivity_zoom1)
    {
        *(float*)(a1 + 5040) = 0.44444445;
    }
    if (config::gameplay::SniperSensitivity_zoom2)
    {
        *(float*)(a1 + 5040) = 0.11111111;
    }

    if (config::gameplay::disablesnipersensitivity)
    {
        *(float*)(a1 + 5040) = 1;
    }
}
