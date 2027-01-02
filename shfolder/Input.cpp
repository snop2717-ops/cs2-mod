#include "pch.h"


bool switchslot = false;
bool lastAttack = false; // put this with your other globals
int attackFrames = 0;    // global / static
bool startSniper = false;

bool __fastcall hooks::hkProcessInput(CCSGOInput* pInput, int nSlot, CUserCmd* pCmd)
{

    __try
    {
        if (config::gameplay::subtickinputfix)
        {
            if (pCmd->csgoUserCmd.pBaseCmd->subtickMovesField.pRep)
            {
                float starting_time = 0;
                for (int i = 0; i < pCmd->csgoUserCmd.pBaseCmd->subtickMovesField.nCurrentSize; i++)
                {
                    CSubtickMoveStep* movement = pCmd->csgoUserCmd.pBaseCmd->subtickMovesField.pRep->tElements[i];
                    if (i == 0)
                        starting_time = movement->flWhen;
              
                    movement->flWhen -= starting_time;
                }
            }

            float starting_time = 0;
            for (int i = 0; i < pInput->SubticksCount; i++)
            {
                CSubtickInput& movement = pInput->Subticks[i];
                if (i == 0)
                    starting_time = movement.flWhen;

                 movement.flWhen -= starting_time;
            }
        } 

        uintptr_t& localPawn = GetLocalPlayerPawn();
        
        if (!localPawn) return ProcessInput(pInput, nSlot, pCmd);

        cs2_sdk::LifeState_t& lifestate = *reinterpret_cast<cs2_sdk::LifeState_t*>(localPawn + runtime_cs2_dumper::C_BaseEntity::m_lifeState);

        if (lifestate != cs2_sdk::LifeState_t::LIFE_ALIVE)
            return ProcessInput(pInput, nSlot, pCmd);

        if (config::gameplay::antihold)
        {
            uintptr_t& weaponServices = *(uintptr_t*)(localPawn + runtime_cs2_dumper::C_BasePlayerPawn::m_pWeaponServices);
            if (weaponServices)
            {
                uintptr_t& hweapon = *(uintptr_t*)(weaponServices + runtime_cs2_dumper::CPlayer_WeaponServices::m_hActiveWeapon);

                if (hweapon)
                {
                    uint32_t index = hweapon & 0x7FFF;
                    uintptr_t weapon = GetBaseEntity(index);

                    uintptr_t econ = weapon + runtime_cs2_dumper::C_EconEntity::m_AttributeManager + runtime_cs2_dumper::C_AttributeContainer::m_Item;

                    WeaponID& weaponID = *(WeaponID*)(econ + runtime_cs2_dumper::C_EconItemView::m_iItemDefinitionIndex);
                    if (weaponID != WeaponID::WEAPON_REVOLVER && weaponID != WeaponID::WEAPON_C4 && weaponID != WeaponID::WEAPON_HEGRENADE && weaponID != WeaponID::WEAPON_FLASHBANG && weaponID != WeaponID::WEAPON_MOLOTOV && weaponID != WeaponID::WEAPON_INCGRENADE && weaponID != WeaponID::WEAPON_SMOKEGRENADE)
                    {
                        pCmd->nButtons.nValue &= ~(int)InputBitMask_t::IN_ATTACK;
                        pCmd->nButtons.nValueScroll &= ~(int)InputBitMask_t::IN_ATTACK;
                        pCmd->nButtons.nValueChanged &= ~(int)InputBitMask_t::IN_ATTACK;
                    }
                }
            }
        }

        if (config::gameplay::bunnyhop)
        {
            if ((pCmd->nButtons.nValue & (int)InputBitMask_t::IN_JUMP))
            {
                pCmd->nButtons.nValue &= ~(int)InputBitMask_t::IN_JUMP;
                pCmd->nButtons.nValueScroll &= ~(int)InputBitMask_t::IN_JUMP;
                pCmd->nButtons.nValueChanged &= ~(int)InputBitMask_t::IN_JUMP;

                bool bGrounded = *(int*)(localPawn + runtime_cs2_dumper::C_BaseEntity::m_fFlags) & (1 << 0);
                if (bGrounded)
                {
                    pCmd->nButtons.nValue |= (int)InputBitMask_t::IN_JUMP;
                    pCmd->nButtons.nValueScroll |= (int)InputBitMask_t::IN_JUMP;
                    pCmd->nButtons.nValueChanged |= (int)InputBitMask_t::IN_JUMP;
                }
            }
        }
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
    }

    return ProcessInput(pInput, nSlot, pCmd);
}