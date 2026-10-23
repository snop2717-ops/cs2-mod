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
                for (int i = 0; i < pCmd->csgoUserCmd.pBaseCmd->subtickMovesField.nCurrentSize; i++)
                {
                    CSubtickMoveStep* movement = pCmd->csgoUserCmd.pBaseCmd->subtickMovesField.pRep->tElements[i];
                    movement->flWhen = 0;
                }
            }

            for (int i = 0; i < pInput->SubticksCount; i++)
            {
                CSubtickInput& movement = pInput->Subticks[i];
                movement.flWhen = 0;
            }

        }
        if (config::gameplay::removesubtick)
        {
            if (pCmd->csgoUserCmd.pBaseCmd->subtickMovesField.pRep)
            {
                for (int i = 0; i < pCmd->csgoUserCmd.pBaseCmd->subtickMovesField.nCurrentSize; i++)
                {
                    CSubtickMoveStep* movement = pCmd->csgoUserCmd.pBaseCmd->subtickMovesField.pRep->tElements[i];
                    pCmd->nButtons.nValue |= movement->nButton;
                    pCmd->nButtons.nValueScroll |= movement->nButton;
                    pCmd->nButtons.nValueChanged |= movement->nButton;
                }
                pCmd->csgoUserCmd.pBaseCmd->subtickMovesField.pRep->nAllocatedSize = 0;

            }

            for (int i = 0; i < pInput->SubticksCount; i++)
            {
                CSubtickInput& movement = pInput->Subticks[i];
                pCmd->nButtons.nValue |= movement.nButton;
                pCmd->nButtons.nValueScroll |= movement.nButton;
                pCmd->nButtons.nValueChanged |= movement.nButton;
            }

            pInput->SubticksCount = 0;
            pCmd->csgoUserCmd.pBaseCmd->subtickMovesField.nCurrentSize = 0;
            pCmd->csgoUserCmd.pBaseCmd->subtickMovesField.nTotalSize = 0;
        }
        uintptr_t localPawn = *(uintptr_t*)(cs2_sdk::offsets::clientBase + cs2_dumper::offsets::client_dll::dwLocalPlayerPawn);
        if (!localPawn) return ProcessInput(pInput, nSlot, pCmd);

        cs2_sdk::LifeState_t& lifestate = *reinterpret_cast<cs2_sdk::LifeState_t*>(localPawn + cs2_dumper::schemas::client_dll::C_BaseEntity::m_lifeState);

        if (lifestate != cs2_sdk::LifeState_t::LIFE_ALIVE)
            return ProcessInput(pInput, nSlot, pCmd);

        if (config::gameplay::antihold)
        {
            pCmd->nButtons.nValue &= ~(int)InputBitMask_t::IN_ATTACK;
            pCmd->nButtons.nValueScroll &= ~(int)InputBitMask_t::IN_ATTACK;
            pCmd->nButtons.nValueChanged &= ~(int)InputBitMask_t::IN_ATTACK;
        }

        if (config::gameplay::bunnyhop)
        {
            if ((pCmd->nButtons.nValue & (int)InputBitMask_t::IN_JUMP))
            {
                pCmd->nButtons.nValue &= ~(int)InputBitMask_t::IN_JUMP;
                pCmd->nButtons.nValueScroll &= ~(int)InputBitMask_t::IN_JUMP;
                pCmd->nButtons.nValueChanged &= ~(int)InputBitMask_t::IN_JUMP;

                bool bGrounded = *(int*)(localPawn + cs2_dumper::schemas::client_dll::C_BaseEntity::m_fFlags) & (1 << 0);
                if (bGrounded)
                {
                    pCmd->nButtons.nValue |= (int)InputBitMask_t::IN_JUMP;
                    pCmd->nButtons.nValueScroll |= (int)InputBitMask_t::IN_JUMP;
                    pCmd->nButtons.nValueChanged |= (int)InputBitMask_t::IN_JUMP;
                }
            }
        }
        uintptr_t& weaponServices =
            *reinterpret_cast<uintptr_t*>(localPawn + cs2_dumper::schemas::client_dll::C_BasePlayerPawn::m_pWeaponServices);
        if (!weaponServices)
            return ProcessInput(pInput, nSlot, pCmd);

        uint32_t& activeWeaponHandle =
            *reinterpret_cast<uint32_t*>(weaponServices + cs2_dumper::schemas::client_dll::CPlayer_WeaponServices::m_hActiveWeapon);
        uint32_t index = activeWeaponHandle & 0x7FFF;

        uintptr_t weapon = GetBaseEntity(index);
        if (!weapon)
            return ProcessInput(pInput, nSlot, pCmd);
        uintptr_t econ = (uintptr_t)weapon + cs2_dumper::schemas::client_dll::C_EconEntity::m_AttributeManager + cs2_dumper::schemas::client_dll::C_AttributeContainer::m_Item;
        WeaponID& weaponID = *(WeaponID*)(econ + cs2_dumper::schemas::client_dll::C_EconItemView::m_iItemDefinitionIndex);

        if (config::gameplay::awp3_1slot)
        {

                if (IsSniper(weaponID, false))
                {
                    bool isAttacked = (pCmd->nButtons.nValue & (int)InputBitMask_t::IN_ATTACK);

                    if (isAttacked)
                    {
                        startSniper = true;
                    }
                    else
                    {
                        startSniper = false;
                        attackFrames = 0;
                    }
                }

                if (startSniper && attackFrames < 2)
                {
                    if (attackFrames < 2)
                    {
                        if (!switchslot)
                            ClientCmd_Unrestricted("slot3");
                        else
                            ClientCmd_Unrestricted("slot1");

                        switchslot = !switchslot;
                        attackFrames++;
                    }
                }
        }

    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
    }
    return ProcessInput(pInput, nSlot, pCmd);
}