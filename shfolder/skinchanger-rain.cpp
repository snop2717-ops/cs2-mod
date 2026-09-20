#include "pch.h"

void LoadPlayerModel(uintptr_t& player)
{
    uintptr_t& playerSceneNode = *(uintptr_t*)(player + cs2_dumper::schemas::client_dll::C_BaseEntity::m_pGameSceneNode);
    if (playerSceneNode)
    {
        const char* playerModelName = *(const char**)(playerSceneNode + cs2_dumper::schemas::client_dll::CSkeletonInstance::m_modelState + cs2_dumper::schemas::client_dll::CModelState::m_ModelName);

        if (fnv1a_64(playerModelName) != string_hashes::kAgents[config::gameplay::currentagent])
        {
            CBufferString custommodel;

            hooks::CBufferString_Insert(
                (__int64*)&custommodel,
                0,
                kAgents[config::gameplay::currentagent],
                -1,
                false);
            hooks::Precache(
                (__int64*)cs2_sdk::offsets::interfaces::g_resource,
                (__int64)&custommodel,
                "");

            hooks::SetModel(player, kAgents[config::gameplay::currentagent]);
        }
    }
}

void UpdateSkins(uintptr_t& player);
void UpdateGloves(uintptr_t& player);
void DoRain(uintptr_t& player, __int64& ParticleManager);
void ClearRain(__int64& ParticleManager);
void UpdateRainSound();

std::vector<unsigned int> particleindexes;
int initrain = 0;
bool wasRoundStart = false;
float nextRainPlay = 0.0f;

void __fastcall hooks::hkFrameStageNotify(void* thisptr, int stage)
{
    __try
    {
        uintptr_t localPawn = hooks::GetLocalPlayer();

        bool isRoundStart = IsRoundStart();

        if (isRoundStart && !wasRoundStart)
        {
            UpdateAllSounds();
            ChangedRain = true;
            ChangedGloves = true;
            UpdateSky();
        }
        if (isRoundStart)
        {
           UpdateFogs();
        }
        wasRoundStart = isRoundStart;

        if (!localPawn)
        {
            return FrameStageNotify(thisptr, stage);
        }

        cs2_sdk::LifeState_t& lifestate = *(cs2_sdk::LifeState_t*)(localPawn + cs2_dumper::schemas::client_dll::C_BaseEntity::m_lifeState);

        if (lifestate != cs2_sdk::LifeState_t::LIFE_ALIVE)
        {
            return FrameStageNotify(thisptr, stage);
        }

        if (stage == 6)
        {
            __int64 ParticleManager = hooks::GetParticleManager();
            if (ParticleManager)
            {
                if (config::graphics::rain_enable)
                {
                    DoRain(localPawn, ParticleManager);
                    UpdateRainSound();
                }

                if (ChangedRain)
                {
                    ClearRain(ParticleManager);
                }
            }
        }

        if (stage == 7)
        {
            if (config::gameplay::currentagent != 0)
            {
                LoadPlayerModel(localPawn);
            }

            if (config::gameplay::skinchanger)
                UpdateSkins(localPawn);

            if (config::gameplay::gloves)
                UpdateGloves(localPawn);
        }
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
    }

    FrameStageNotify(thisptr, stage);
}

inline WeaponID weaponID = (WeaponID)-1;

CPaintKit* __fastcall hooks::hkConstructPaintKitInstance2(__int64 a1)
{
    weaponID = *(WeaponID*)(a1 + cs2_dumper::schemas::client_dll::C_EconItemView::m_iItemDefinitionIndex);

    return ConstructPaintKitInstance2(a1);
}

CPaintKit* __fastcall hooks::hkConstructPaintKitInstance(__int64 a1, int a2)
{
    SkinEntry& customskin = GetCustomPaintkit(weaponID);
    if (customskin.paintKit != 0 && config::gameplay::skinchanger)
    {
        a2 = customskin.paintKit;
    }

    if (IsGlove(weaponID))
    {
        if (const GloveInfo* glove = GetSelectedGlove())
        {
            const SkinEntry& gloveskin = GetSelectedGloveSkin(*glove);
            if (gloveskin.paintKit != 0)
                a2 = gloveskin.paintKit;
        }
    }

    weaponID = (WeaponID)-1;

    return ConstructPaintKitInstance(a1, a2);
}

const char** __fastcall hooks::hkGetModelPath(__int64 a1, const char** a2)
{
    const char** result = GetModelPath(a1, a2);
    __try
    {
        if (result)
        {
            if (strstr(*result, "knife") && config::gameplay::skinchanger && !Demo)
            {
                *a2 = kKnives[config::gameplay::selectedknife].model;
                *result = kKnives[config::gameplay::selectedknife].model;
                hooks::SetModel(a1, *a2);
            }
        }
    }

    __except (EXCEPTION_EXECUTE_HANDLER)
    {
    }

    return result;
}

char __fastcall hooks::hkCanViewModelRain(__int64 a1)
{
    static uintptr_t addr =
        FindSignature("client.dll", "80 BB ? ? ? ? 00 F3 0F 10 8B ? ? ? ? 74");

    static uint32_t boolOffset =
        *reinterpret_cast<uint32_t*>(addr + 2);

    static uint32_t floatOffset =
        *reinterpret_cast<uint32_t*>(addr + 11);

    if (config::graphics::enablemapoptimization)
    {
        *(float*)(a1 + floatOffset) = 0;
        *(bool*)(a1 + boolOffset) = false;
    }
    if (config::graphics::rain_viewmodel_enable)
    {
        *(float*)(a1 + floatOffset) = 1;
        *(bool*)(a1 + boolOffset) = true;
    }

    return CanViewModelRain(a1);
}

void ApplyStickers(uintptr_t& econ)
{
    for (int stickerslot = 0; stickerslot < 5; stickerslot++)
    {
        if (config::gameplay::StickerSelections[stickerslot].id == 0)
            continue;

        std::string strslot = "sticker slot " + std::to_string(stickerslot);
        std::string strid = strslot + " id";
        std::string strwear = strslot + " wear";
        std::string strscale = strslot + " scale";
        std::string stroffsetx = strslot + " offset x";
        std::string stroffsety = strslot + " offset y";

        hooks::SetAttributeName(econ, strid.c_str(), std::bit_cast<float>(kStickers[config::gameplay::StickerSelections[stickerslot].id].id));
        hooks::SetAttributeName(econ, strwear.c_str(), config::gameplay::StickerSelections[stickerslot].wear);
        hooks::SetAttributeName(econ, strscale.c_str(), config::gameplay::StickerSelections[stickerslot].scale);
        hooks::SetAttributeName(econ, stroffsetx.c_str(), config::gameplay::StickerSelections[stickerslot].x);
        hooks::SetAttributeName(econ, stroffsety.c_str(), config::gameplay::StickerSelections[stickerslot].y);
    }
}


void __fastcall hooks::hkUpdateSubClass(uintptr_t a1)
{
    if (!a1)
    {
        return UpdateSubClass(a1);
    }

    uintptr_t econ = a1 + cs2_dumper::schemas::client_dll::C_EconEntity::m_AttributeManager + cs2_dumper::schemas::client_dll::C_AttributeContainer::m_Item;
    WeaponID& weaponID = *(WeaponID*)(econ + cs2_dumper::schemas::client_dll::C_EconItemView::m_iItemDefinitionIndex);

    if (config::gameplay::skinchanger && !Demo)
    {
        if (config::gameplay::skinchanger)
        {
            if (IsKnife(weaponID))
            {
                *(int*)((uintptr_t)a1 + cs2_dumper::schemas::client_dll::C_BaseEntity::m_nSubclassID) = kKnives[config::gameplay::selectedknife].subclassID;
                *(WeaponID*)(econ + cs2_dumper::schemas::client_dll::C_EconItemView::m_iItemDefinitionIndex) = kKnives[config::gameplay::selectedknife].itemDef;
            }
        }
    }

    UpdateSubClass(a1);

    if (IsNonPistolGun(weaponID) && config::gameplay::selected_weaponmodel != 0)
    { 
        *(int*)((uintptr_t)a1 + cs2_dumper::schemas::client_dll::C_BaseEntity::m_nSubclassID) = kWeapons[config::gameplay::selected_weaponmodel].subclassID;
        *(WeaponID*)(econ + cs2_dumper::schemas::client_dll::C_EconItemView::m_iItemDefinitionIndex) = kWeapons[config::gameplay::selected_weaponmodel].itemDef;
    }

    UpdateSubClass(a1);

    if (config::gameplay::skinchanger && !Demo)
    {
        WeaponID& weaponID = *(WeaponID*)(econ + cs2_dumper::schemas::client_dll::C_EconItemView::m_iItemDefinitionIndex);
        SkinEntry& customskin = GetCustomPaintkit(weaponID);

        if (customskin.paintKit != 0)
        {
            WeaponSkins& currentweapon = GetCustomWeaponSkin(weaponID);

            *(int32_t*)(a1 + cs2_dumper::schemas::client_dll::C_EconEntity::m_nFallbackPaintKit) = customskin.paintKit;
            *(bool*)(econ + cs2_dumper::schemas::client_dll::C_EconItemView::m_bDisallowSOC) = false;
            *(bool*)(econ + cs2_dumper::schemas::client_dll::C_EconItemView::m_bRestoreCustomMaterialAfterPrecache) = true;
            *(float*)(a1 + cs2_dumper::schemas::client_dll::C_EconEntity::m_flFallbackWear) = currentweapon.wear;
            *(int32_t*)(a1 + cs2_dumper::schemas::client_dll::C_EconEntity::m_nFallbackSeed) = currentweapon.seed;
            *(uint32_t*)(econ + cs2_dumper::schemas::client_dll::C_EconItemView::m_iItemIDHigh) = -1;
            *(uint32_t*)(econ + cs2_dumper::schemas::client_dll::C_EconItemView::m_iItemIDLow) = -1;
            *(uint32_t*)(econ + cs2_dumper::schemas::client_dll::C_EconItemView::m_iAccountID) = -1;
            *(uint64_t*)(econ + cs2_dumper::schemas::client_dll::C_EconItemView::m_iItemID) = -1;

            if (currentweapon.stattrack)
            {
                *(int*)((uintptr_t)a1 + cs2_dumper::schemas::client_dll::C_EconEntity::m_nFallbackStatTrak) = currentweapon.seed;
            }
        }
        ApplyStickers(econ);
    }
}

void DoRain(uintptr_t& player, __int64& ParticleManager)
{
    if (initrain < config::graphics::rain_amount)
    {
        unsigned int particleindex;
        CBufferString custommodel;

        hooks::CBufferString_Insert(
            (__int64*)&custommodel,
            0,
            config::graphics::weathers[config::graphics::weather],
            -1,
            false);
        hooks::Precache(
            (__int64*)cs2_sdk::offsets::interfaces::g_resource,
            (__int64)&custommodel,
            "");

        hooks::CreateParticleEffect(ParticleManager, &particleindex, config::graphics::weathers[config::graphics::weather], 2, 0ll, 0ll, 0ll, 0);
        particleindexes.push_back(particleindex);
    }

    Vector& playerpos = *(Vector*)(player + cs2_dumper::schemas::client_dll::C_BasePlayerPawn::m_vOldOrigin);
    for (auto& index : particleindexes)
        hooks::SetParticleControlPoint(ParticleManager, index, 0, (__int64)&playerpos, 0);

    initrain++;
}

void ClearRain(__int64& ParticleManager)
{
    for (auto& index : particleindexes)
        hooks::RemoveParticle(ParticleManager, index, true, 0);

    particleindexes.clear();
    initrain = 0;
    nextRainPlay = 0;
    ChangedRain = false;
    hooks::StopAllSounds();
}

void UpdateRainSound()
{
    uintptr_t& globalvars = *(uintptr_t*)(cs2_sdk::offsets::clientBase + cs2_dumper::offsets::client_dll::dwGlobalVars);

    float& currentTime = *(float*)(globalvars + 0x30);

    if (currentTime >= nextRainPlay)
    {
        hooks::Playsound("sounds/diagnostics/rain_light_lp_01");
        nextRainPlay = currentTime + (29.323062f * 60);
    }
}

void UpdateSkins(uintptr_t& player)
{
    uintptr_t& weaponServices = *(uintptr_t*)(player + cs2_dumper::schemas::client_dll::C_BasePlayerPawn::m_pWeaponServices);
    if (!weaponServices) return;

    uintptr_t& hActiveWeapon = *(uintptr_t*)(weaponServices + cs2_dumper::schemas::client_dll::CPlayer_WeaponServices::m_hActiveWeapon);

    uint32_t index = hActiveWeapon & 0x7FFF;

    uintptr_t weapon = GetBaseEntity(index);
    if (!weapon) return;

    uintptr_t econ = weapon + cs2_dumper::schemas::client_dll::C_EconEntity::m_AttributeManager + cs2_dumper::schemas::client_dll::C_AttributeContainer::m_Item;
    WeaponID& weaponID = *(WeaponID*)(econ + cs2_dumper::schemas::client_dll::C_EconItemView::m_iItemDefinitionIndex);

    SkinEntry& customskin = GetCustomPaintkit(weaponID);

    if (IsNonPistolGun(weaponID) && config::gameplay::selected_weaponmodel != 0)
    {
        uintptr_t& weaponSceneNode = *(uintptr_t*)(weapon + cs2_dumper::schemas::client_dll::C_BaseEntity::m_pGameSceneNode);
        if (weaponSceneNode)
        {
            const char* weaponModelName = *(const char**)(weaponSceneNode + cs2_dumper::schemas::client_dll::CSkeletonInstance::m_modelState + cs2_dumper::schemas::client_dll::CModelState::m_ModelName);

            if (fnv1a_64(weaponModelName) != string_hashes::kWeaponModels[config::gameplay::selected_weaponmodel])
            {
                hooks::SetModel(weapon, kWeapons[config::gameplay::selected_weaponmodel].modelPath);
            }
        }
    }

    if (customskin.paintKit != 0)
        hooks::SetBodyGroup(weapon, 0, customskin.m_isUsingOldModel);
}

void UpdateGloves(uintptr_t& player)
{
    uintptr_t econ = player + cs2_dumper::schemas::client_dll::C_CSPlayerPawn::m_EconGloves;
    WeaponID& weaponID = *(WeaponID*)(econ + cs2_dumper::schemas::client_dll::C_EconItemView::m_iItemDefinitionIndex);

    const GloveInfo* glove = GetSelectedGlove();
    if (*(cs2_sdk::WeaponID*)(econ + cs2_dumper::schemas::client_dll::C_EconItemView::m_iItemDefinitionIndex) != glove->itemDef || ChangedGloves)
    {
        const SkinEntry& gloveskin = GetSelectedGloveSkin(*glove);

        *(bool*)(econ + cs2_dumper::schemas::client_dll::C_EconItemView::m_bInitialized) = true;
        *(bool*)(econ + cs2_dumper::schemas::client_dll::C_EconItemView::m_bDisallowSOC) = false;
        *(uint32_t*)(econ + cs2_dumper::schemas::client_dll::C_EconItemView::m_iItemIDHigh) = -1;
        *(uint32_t*)(econ + cs2_dumper::schemas::client_dll::C_EconItemView::m_iItemIDLow) = -1;
        *(uint32_t*)(econ + cs2_dumper::schemas::client_dll::C_EconItemView::m_iAccountID) = -1;
        *(uint64_t*)(econ + cs2_dumper::schemas::client_dll::C_EconItemView::m_iItemID) = -1;
        *(cs2_sdk::WeaponID*)(econ + cs2_dumper::schemas::client_dll::C_EconItemView::m_iItemDefinitionIndex) = glove->itemDef;
        hooks::SetBodyGroup(player, 0, 1);
        ChangedGloves = false;
        *(bool*)(player + cs2_dumper::schemas::client_dll::C_CSPlayerPawn::m_bNeedToReApplyGloves) = true;
    }
}