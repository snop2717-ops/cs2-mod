#pragma once
#include "pch.h"

inline int find_free_ps_cb_slot(ID3D11DeviceContext* ctx)
{
    ID3D11Buffer* buffers[D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT] = {};

    ctx->PSGetConstantBuffers(
        0,
        D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT,
        buffers);

    int freeSlot = -1;

    for (int i = 0; i < D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT; i++)
    {
        if (buffers[i] == nullptr)
        {
            freeSlot = i;
            break;
        }
    }

    for (auto* buffer : buffers)
    {
        if (buffer)
            buffer->Release();
    }

    return freeSlot;
}

inline std::string GetSteamPath()
{
    HKEY hKey;
    char path[MAX_PATH];
    DWORD size = sizeof(path);

    if (RegOpenKeyExA(
            HKEY_CURRENT_USER,
            "Software\\Valve\\Steam",
            0,
            KEY_READ,
            &hKey) == ERROR_SUCCESS)
    {
        if (RegQueryValueExA(
                hKey,
                "SteamPath",
                nullptr,
                nullptr,
                reinterpret_cast<LPBYTE>(path),
                &size) == ERROR_SUCCESS)
        {
            RegCloseKey(hKey);
            return path;
        }

        RegCloseKey(hKey);
    }

    return {};
}

inline std::string GetcsgoPath()
{
    static std::string exepath = std::filesystem::current_path().string();

    std::string path = exepath;
    path = path.substr(0, path.find_last_of('\\'));

    std::string path2 = path;
    path2 = path2.substr(0, path.find_last_of('\\'));

    std::string result = path2 + "\\" + "csgo";

    return result;
}


inline std::string GetcurrentPath()
{
    static std::string exepath = std::filesystem::current_path().string();

    std::string path = exepath;
    path = path.substr(0, path.find_last_of('\\'));

    return path;
}
inline std::string GetVideoPath()
{
    char path[MAX_PATH]{};

    if (SUCCEEDED(
            SHGetFolderPathA(
                nullptr,
                CSIDL_MYVIDEO,
                nullptr,
                SHGFP_TYPE_CURRENT,
                path)))
    {
        return std::string(path) + "\\video.mp4";
    }

    return "video.mp4";
}
inline const char* SchemaClassNameOf(uintptr_t entity)
    {
    uintptr_t EntityIdentity = *(uintptr_t*)(entity + cs2_dumper::schemas::client_dll::CEntityInstance::m_pEntity);

    if (!entity || !EntityIdentity)
        return nullptr;
    uintptr_t classInfo = *reinterpret_cast<uintptr_t*>(
         EntityIdentity + 0x8);

    if (!classInfo)
        return nullptr;
    const auto nameContainer = *reinterpret_cast<std::uintptr_t*>(classInfo + 0x8);
    if (!nameContainer)
        return nullptr;
    return *reinterpret_cast<const char**>(nameContainer + 0x8);
}

inline char* read_classname(uintptr_t ent)
{
    auto identity = *(uintptr_t*)(ent + cs2_dumper::schemas::client_dll::CEntityInstance::m_pEntity);
    if (!identity)
        return {};

    auto buffer = *(char**)(identity + cs2_dumper::schemas::client_dll::CEntityIdentity::m_designerName);
    if (!buffer)
        return {};

    return buffer;
}

inline SkinEntry& GetCustomPaintkit(const WeaponID& weaponID)
{
    for (auto& ws : weaponSkinTable)
    {
        if (ws.weaponID == weaponID)
        {
            int idx = config::gameplay::SkinSelections[(int)weaponID];
            if (idx < 0 || idx >= (int)ws.skins.size())
                idx = 0;
            return ws.skins[idx];
        }
    }
    static SkinEntry Empty;
    return Empty;
}

inline WeaponSkins& GetCustomWeaponSkin(const WeaponID& weaponID)
{
    for (auto& ws : weaponSkinTable)
    {
        if (ws.weaponID == weaponID)
        {
            return ws;
        }
    }
    static WeaponSkins Empty;
    return Empty;
}

inline bool IsKnife(const WeaponID& weaponID)
{
    return (weaponID == WeaponID::WEAPON_KNIFE ||
            weaponID == WeaponID::WEAPON_KNIFE_T ||
            weaponID == WeaponID::WEAPON_KNIFE_BAYONET ||
            weaponID == WeaponID::WEAPON_KNIFE_FLIP ||
            weaponID == WeaponID::WEAPON_KNIFE_GUT ||
            weaponID == WeaponID::WEAPON_KNIFE_KARAMBIT ||
            weaponID == WeaponID::WEAPON_KNIFE_M9_BAYONET ||
            weaponID == WeaponID::WEAPON_KNIFE_TACTICAL ||        // Huntsman
            weaponID == WeaponID::WEAPON_KNIFE_FALCHION ||
            weaponID == WeaponID::WEAPON_KNIFE_SURVIVAL_BOWIE ||
            weaponID == WeaponID::WEAPON_KNIFE_BUTTERFLY ||
            weaponID == WeaponID::WEAPON_KNIFE_PUSH ||            // Shadow Daggers
            weaponID == WeaponID::WEAPON_KNIFE_CORD ||            // Paracord
            weaponID == WeaponID::WEAPON_KNIFE_CANIS ||           // Survival
            weaponID == WeaponID::WEAPON_KNIFE_URSUS ||
            weaponID == WeaponID::WEAPON_KNIFE_GYPSY_JACKKNIFE || // Navaja
            weaponID == WeaponID::WEAPON_KNIFE_OUTDOOR ||         // Nomad
            weaponID == WeaponID::WEAPON_KNIFE_STILETTO ||
            weaponID == WeaponID::WEAPON_KNIFE_WIDOWMAKER ||      // Talon
            weaponID == WeaponID::WEAPON_KNIFE_SKELETON ||
            weaponID == WeaponID::WEAPON_KNIFE_CSS ||             // Classic
            weaponID == WeaponID::WEAPON_KNIFE_KUKRI);
}

inline bool IsGlove(const WeaponID& weaponID)
{
    return (weaponID == WeaponID::STUDDED_BLOODHOUND_GLOVES ||
            weaponID == WeaponID::STUDDED_BROKENFANG_GLOVES ||
            weaponID == WeaponID::T_GLOVES ||
            weaponID == WeaponID::CT_GLOVES ||
            weaponID == WeaponID::SPORTY_GLOVES ||
            weaponID == WeaponID::SLICK_GLOVES ||
            weaponID == WeaponID::LEATHER_HANDWRAPS ||
            weaponID == WeaponID::MOTORCYCLE_GLOVES ||
            weaponID == WeaponID::SPECIALIST_GLOVES ||
            weaponID == WeaponID::STUDDED_HYDRA_GLOVES);
}

// Returns the glove the user picked in the menu, or nullptr when the glove changer
// is off / set to "None (keep equipped)".
inline const GloveInfo* GetSelectedGlove()
{
    if (!config::gameplay::gloves)
        return nullptr;

    int idx = config::gameplay::selectedglove;
    if (idx <= 0 || idx >= (int)kGloves.size())
        return nullptr;

    return &kGloves[idx];
}

inline const SkinEntry& GetSelectedGloveSkin(const GloveInfo& glove)
{
    int idx = config::gameplay::SkinSelections[(int)glove.itemDef];
    if (idx < 0 || idx >= (int)glove.skins.size())
        idx = 0;

    return glove.skins[idx];
}

inline bool IsSniper(const WeaponID& weaponID, bool automaticsniper = true)
{
    return weaponID == WeaponID::WEAPON_AWP ||
           weaponID == WeaponID::WEAPON_SSG08 ||
           (automaticsniper &&
            (weaponID == WeaponID::WEAPON_G3SG1 ||
             weaponID == WeaponID::WEAPON_SCAR20));
}
inline bool IsPistol(const WeaponID& weaponID)
{
    return (
        weaponID == WeaponID::WEAPON_DEAGLE ||
        weaponID == WeaponID::WEAPON_USP_SILENCER ||
        weaponID == WeaponID::WEAPON_TEC9 ||
        weaponID == WeaponID::WEAPON_CZ75A ||
        weaponID == WeaponID::WEAPON_GLOCK ||
        weaponID == WeaponID::WEAPON_P250 ||
        weaponID == WeaponID::WEAPON_HKP2000 ||
        weaponID == WeaponID::WEAPON_FIVESEVEN ||
        weaponID == WeaponID::WEAPON_REVOLVER ||
        weaponID == WeaponID::WEAPON_ELITE);
}

inline bool IsInMatch()
{
    uintptr_t networkGameClient = *(uintptr_t*)(cs2_sdk::offsets::engineBase + cs2_dumper::offsets::engine2_dll::dwNetworkGameClient);
    if (!networkGameClient)
        return false;

    int signOnState = *(int*)(networkGameClient + cs2_dumper::offsets::engine2_dll::dwNetworkGameClient_signOnState);

    return signOnState == 6;
}

inline bool IsRoundStart()
{
    uintptr_t gameRules = *(uintptr_t*)(cs2_sdk::offsets::clientBase + cs2_dumper::offsets::client_dll::dwGameRules);
    if (!gameRules)
        return false;

    return *(bool*)(gameRules + cs2_dumper::schemas::client_dll::C_CSGameRules::m_bFreezePeriod);
}

inline std::pair<std::vector<uint8_t>, std::string> ParseSignature(const char* sig)
{
    std::vector<uint8_t> bytes;
    std::string mask;

    const char* ptr = sig;
    while (*ptr)
    {
        if (*ptr == ' ')
        {
            ptr++;
            continue;
        }
        if (*ptr == '?')
        {
            bytes.push_back(0);
            mask += '?';
            ptr += (*(ptr + 1) == '?' ? 2 : 1);
        }
        else
        {
            bytes.push_back((uint8_t)strtol(ptr, nullptr, 16));
            mask += 'x';
            ptr += 2;
        }
    }
    return { bytes, mask };
}
inline uintptr_t FindSignature(const char* moduleName, const char* signature)
{
    HMODULE hModule = GetModuleHandleA(moduleName);
    if (!hModule)
        return 0;

    MODULEINFO modInfo{};
    if (!GetModuleInformation(
            GetCurrentProcess(), hModule, &modInfo, sizeof(modInfo)))
        return 0;

    auto [pattern, mask] = ParseSignature(signature);

    const size_t patternLen = pattern.size();

    if (patternLen == 0 || mask.size() != patternLen ||
        patternLen > modInfo.SizeOfImage)
        return 0;

    const auto* start =
        reinterpret_cast<const uint8_t*>(hModule);

    const size_t imageSize = modInfo.SizeOfImage;
    const size_t lastOffset = imageSize - patternLen;

    // Find the last fixed byte in the pattern.
    size_t anchor = patternLen;
    for (size_t i = patternLen; i-- > 0;)
    {
        if (mask[i] == 'x')
        {
            anchor = i;
            break;
        }
    }

    // An all-wildcard signature matches the first position.
    if (anchor == patternLen)
        return reinterpret_cast<uintptr_t>(start);

    const uint8_t anchorByte = pattern[anchor];

    for (size_t offset = 0; offset <= lastOffset; ++offset)
    {
        if (start[offset + anchor] != anchorByte)
            continue;

        size_t i = 0;
        for (; i < patternLen; ++i)
        {
            if (mask[i] == 'x' && start[offset + i] != pattern[i])
                break;
        }

        if (i == patternLen)
            return reinterpret_cast<uintptr_t>(start + offset);
    }

    return 0;
}

inline void* GetVFunc(void* thisptr, size_t index)
{
    return (*static_cast<void***>(thisptr))[index];
}
inline bool IsNonPistolGun(const WeaponID& weaponID)
{
    return (
        // Assault / battle rifles
        weaponID == WeaponID::WEAPON_AK47 ||
        weaponID == WeaponID::WEAPON_M4A1 ||
        weaponID == WeaponID::WEAPON_M4A1_SILENCER ||
        weaponID == WeaponID::WEAPON_FAMAS ||
        weaponID == WeaponID::WEAPON_GALILAR ||
        weaponID == WeaponID::WEAPON_AUG ||
        weaponID == WeaponID::WEAPON_SG556 ||

        // SMGs
        weaponID == WeaponID::WEAPON_MAC10 ||
        weaponID == WeaponID::WEAPON_MP5SD ||
        weaponID == WeaponID::WEAPON_MP7 ||
        weaponID == WeaponID::WEAPON_MP9 ||
        weaponID == WeaponID::WEAPON_P90 ||
        weaponID == WeaponID::WEAPON_UMP45 ||
        weaponID == WeaponID::WEAPON_BIZON ||

        // Shotguns
        weaponID == WeaponID::WEAPON_NOVA ||
        weaponID == WeaponID::WEAPON_XM1014 ||
        weaponID == WeaponID::WEAPON_MAG7 ||
        weaponID == WeaponID::WEAPON_SAWEDOFF ||

        // Sniper rifles
        weaponID == WeaponID::WEAPON_AWP ||
        weaponID == WeaponID::WEAPON_SSG08 ||
        weaponID == WeaponID::WEAPON_G3SG1 ||
        weaponID == WeaponID::WEAPON_SCAR20 ||

        // Machine guns
        weaponID == WeaponID::WEAPON_M249 ||
        weaponID == WeaponID::WEAPON_NEGEV);
}
inline bool IsAug(const WeaponID& weaponID)
{
    return (
        // Assault / battle rifles
        weaponID == WeaponID::WEAPON_SG556 ||
        weaponID == WeaponID::WEAPON_AUG);
}
inline void ClientCmd_Unrestricted(const char* szCmd)
{
    using fn = void(__thiscall*)(void* thisptr, unsigned int a2, const char* cmd, char a4, __int64 a5, __int64 a6);
    void* engine = (void*)cs2_sdk::offsets::interfaces::g_engine;
        auto func = reinterpret_cast<fn>(GetVFunc(engine, 51));
        if (func)
            func(engine, 0, szCmd, 1, 0x7FFEF001, 0);
}

inline uintptr_t GetLocalPlayerPawn()
{
    // Primary signature → dwPrediction
    static auto pred = FindSignature("client.dll",
                                     "48 8D 05 ? ? ? ? C3 CC CC CC CC CC CC CC CC 40 53 56 41 54");
    if (!pred)
        return 0;

    // Resolve RIP-relative LEA
    uintptr_t dwPrediction = pred + 7 + *reinterpret_cast<int32_t*>(pred + 3);

    static auto secondary = FindSignature("client.dll",
                                          "4C 39 B6 ? ? ? ? 74 ? 44 88 BE");
    if (!secondary)
        return 0;

    int32_t rel = *reinterpret_cast<int32_t*>(secondary + 3);

    // Final offset (RVA)
    return *(uintptr_t*)(dwPrediction + rel);
}

inline uintptr_t GetEntityList()
{
    static auto instr = FindSignature("client.dll",
                               "48 89 0D ? ? ? ? E9 ? ? ? ? CC");

    if (!instr)
        return 0;

    uintptr_t dwEntityList = instr + 7 + *reinterpret_cast<int32_t*>(instr + 3);

    return *(uintptr_t*)dwEntityList;
}

inline uintptr_t GetBaseEntity(uintptr_t index)
{
    uintptr_t entityList = GetEntityList();

    if (!entityList)
        return 0;

    uintptr_t listEntry = *reinterpret_cast<uintptr_t*>(entityList + (8 * ((index & 0x7FFF) >> 9)) + 16);
    if (!listEntry)
        return 0;

    uintptr_t entity = *reinterpret_cast<uintptr_t*>(listEntry + 0x70 * (index & 0x1FF));

    return entity;
}

inline uintptr_t GetBaseEntityFromHandle(uintptr_t index)
{
    index &= 0x7FFF;

    uintptr_t entityList = GetEntityList();

    if (!entityList)
        return 0;

    uintptr_t listEntry = *reinterpret_cast<uintptr_t*>(entityList + (8 * ((index & 0x7FFF) >> 9)) + 16);
    if (!listEntry)
        return 0;

    uintptr_t entity = *reinterpret_cast<uintptr_t*>(listEntry + 0x70 * (index & 0x1FF));

    return entity;
}