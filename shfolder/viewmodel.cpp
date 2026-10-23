#include "pch.h"

using namespace cs2_sdk;


struct IronSightData
{
    float x = 0, z = 0;
    float x_rot = 0, y_rot = 0;
};

std::unordered_map<WeaponID, IronSightData> ironsightweapons = {
    { WeaponID::WEAPON_GLOCK, { -2.803, 0.900, -1.350,  } },
    { WeaponID::WEAPON_HKP2000, { -2.805, 1.084 } },
    { WeaponID::WEAPON_TEC9, { -5.130, 2.700 } },
    { WeaponID::WEAPON_DEAGLE, { -3.800, 0.345 } },
    { WeaponID::WEAPON_CZ75A, { -2.810, -1, -5.650 } },
    { WeaponID::WEAPON_P250, { -2.780, 2.000, 4.100 } },
    { WeaponID::WEAPON_FIVESEVEN, { -2.780, 2.000, 4.470 } },
    { WeaponID::WEAPON_REVOLVER, { -3.647, 1.020, 0.820 } },
    { WeaponID::WEAPON_USP_SILENCER, { -2.820, 1.190 } },
    { WeaponID::WEAPON_MAC10, { -6.190 + -0.015, 0, -3.750 } },
    { WeaponID::WEAPON_MP9, { -4.740 + -0.020, -1.000, -5.400 } },
    { WeaponID::WEAPON_M4A1_SILENCER, { -5.405, 0.280, -0.010, -0.015 } },
    { WeaponID::WEAPON_M4A1, { -5.200, 0, -1.325, -0.170 } },
    { WeaponID::WEAPON_AK47, { -5.000 + -0.020, 0, -2.270 } },
    { WeaponID::WEAPON_NOVA, { -4.280 + -0.035, 0, -3.700, -0.060 } },
    { WeaponID::WEAPON_MP5SD, { -5.200, 0, -3.260 } },
    { WeaponID ::WEAPON_BIZON, { -5.090, 0.990, 0, 0.008 } },
    { WeaponID::WEAPON_P90, { -5.100, -0.300, 0.150, 0.230 } },
    { WeaponID::WEAPON_AUG, { -3.610, 0.050, -0.125, -0.015 } },
    { WeaponID::WEAPON_SG556, { -5.140, 1.225, 0, -0.060 } },
    { WeaponID::WEAPON_GALILAR, { -5.325, 0, -2.655, -0.003 } },
    { WeaponID::WEAPON_FAMAS, { -6.200, 0, -2.265 } },
    { WeaponID::WEAPON_XM1014, { -4.305, 0, -4.425 } },
    { WeaponID::WEAPON_NEGEV, { -7.800 + 0.135, 0, -2.600 } },
    { WeaponID::WEAPON_MP7, { -5.250, -1, -4.810, 0.125 } },
    { WeaponID::WEAPON_UMP45, { -5.125, 0, -2.520 } },
    { WeaponID::WEAPON_SCAR20, { -5.255, -0.125 } },
    { WeaponID::WEAPON_SSG08, { -5.860, -0.525 } },
    { WeaponID::WEAPON_AWP, { -5.000, -1.220 } },
    { WeaponID::WEAPON_G3SG1, { -4.950, -0.300 } },
    { WeaponID::WEAPON_SAWEDOFF, { -4.325, 0, -3.650 } },
    { WeaponID::WEAPON_M249, { -7.585 + 0.010, 0, -1.985 } },
    { WeaponID::WEAPON_MAG7, { -6.370, 0, -5.575 } }
};

void __fastcall hooks::hkGetViewModelOffset(
    __int64 a1,
    Vector* viewmodelOffsets,
    float* viewmodelFov)
{
    GetViewModelOffset(a1, viewmodelOffsets, viewmodelFov);
    if (config::gameplay::viewmodel::ironsight)
    {
        uintptr_t localPawn = *(uintptr_t*)(cs2_sdk::offsets::clientBase + cs2_dumper::offsets::client_dll::dwLocalPlayerPawn);

        if (localPawn)
        {
            uintptr_t weaponServices =
                *(uintptr_t*)(localPawn +
                              cs2_dumper::schemas::client_dll::C_BasePlayerPawn::m_pWeaponServices);

            if (weaponServices)
            {
                uintptr_t hActiveWeapon =
                    *(uintptr_t*)(weaponServices +
                                  cs2_dumper::schemas::client_dll::CPlayer_WeaponServices::m_hActiveWeapon);

                uint32_t index = hActiveWeapon & 0x7FFF;

                uintptr_t weapon = GetBaseEntity(index);

                if (weapon)
                {
                    uintptr_t econ =
                        weapon +
                        cs2_dumper::schemas::client_dll::C_EconEntity::m_AttributeManager +
                        cs2_dumper::schemas::client_dll::C_AttributeContainer::m_Item;

                    WeaponID weaponID =
                        *(WeaponID*)(econ +
                                     cs2_dumper::schemas::client_dll::C_EconItemView::m_iItemDefinitionIndex);

                    auto it = ironsightweapons.find(weaponID);

                    if (it != ironsightweapons.end())
                    {
                        const auto& data = it->second;

                        viewmodelOffsets->x = data.x;
                        viewmodelOffsets->z = data.z;
                    }
                }
            }
        }
    }

    viewmodelOffsets->y = config::gameplay::viewmodel::distance;
    *viewmodelFov = (90.0f + config::gameplay::viewmodel::fov) - Currentfov;
    viewmodelOffsets->z -= config::gameplay::viewmodel::down;
}

bool __fastcall hooks::hkCalcViewModel(
    __int64 a1,
    Vector* position,
    Vector* rotation)
{

    if (config::gameplay::viewmodel::ironsight)
    {
        uintptr_t localPawn = *(uintptr_t*)(cs2_sdk::offsets::clientBase + cs2_dumper::offsets::client_dll::dwLocalPlayerPawn);

        if (localPawn)
        {
            uintptr_t weaponServices =
                *(uintptr_t*)(localPawn +
                              cs2_dumper::schemas::client_dll::C_BasePlayerPawn::m_pWeaponServices);

            if (weaponServices)
            {
                uintptr_t hActiveWeapon =
                    *(uintptr_t*)(weaponServices +
                                  cs2_dumper::schemas::client_dll::CPlayer_WeaponServices::m_hActiveWeapon);

                uint32_t index = hActiveWeapon & 0x7FFF;

                uintptr_t weapon = GetBaseEntity(index);

                if (weapon)
                {
                    uintptr_t econ =
                        weapon +
                        cs2_dumper::schemas::client_dll::C_EconEntity::m_AttributeManager +
                        cs2_dumper::schemas::client_dll::C_AttributeContainer::m_Item;

                    WeaponID weaponID =
                        *(WeaponID*)(econ +
                                     cs2_dumper::schemas::client_dll::C_EconItemView::m_iItemDefinitionIndex);

                    auto it = ironsightweapons.find(weaponID);

                    if (it != ironsightweapons.end())
                    {
                        const auto& data = it->second;

                        rotation->x += data.x_rot;
                        rotation->y += data.y_rot;
                    }
                }
            }
        }
    }

    Vector oldpos = *position;

    bool result = CalcViewModel(a1, position, rotation);



    if (config::gameplay::viewmodel::disablesway)
    {
        *position = oldpos;
    }

    if (config::gameplay::viewmodel::left)
    {
        position->x = oldpos.x - (position->x - oldpos.x);

    }

    return result;
}