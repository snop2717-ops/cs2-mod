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
    uintptr_t EntityIdentity = *(uintptr_t*)(entity + runtime_cs2_dumper::CEntityInstance::m_pEntity);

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
    auto identity = *(uintptr_t*)(ent + runtime_cs2_dumper::CEntityInstance::m_pEntity);
    if (!identity)
        return {};

    auto buffer = *(char**)(identity + runtime_cs2_dumper::CEntityIdentity::m_designerName);
    if (!buffer)
        return {};

    return buffer;
}

inline const SkinEntry& GetCustomPaintkit(const WeaponID& weaponID)
{
    for (auto& ws : weaponSkinTable)
    {
        if (ws.weaponID == weaponID)
        {
            int idx = config::gameplay::SkinSelections[(int)weaponID];

            return kAllSkins[idx];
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
inline GloveInfo& GetSelectedGlove()
{
    return kGloves[config::gameplay::selectedglove];
}

inline SkinEntry& GetSelectedGloveSkin(GloveInfo& glove)
{
    return glove.skins[config::gameplay::SkinSelections[(int)glove.itemDef]];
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
inline QAngle& GetCurrentAngles()
{
    // Primary signature → dwCSGOInput
    static auto instr = FindSignature("client.dll",
                                      "48 89 05 ? ? ? ? 0F 57 C0 0F 11 05");

    // Resolve RIP-relative
    uintptr_t dwCSGOInput = instr + 7 + *reinterpret_cast<int32_t*>(instr + 3);

    // Secondary pattern → relative offset to ViewAngles
    static auto secondary = FindSignature("client.dll",
                                          "F2 42 0F 10 84 28 ? ? ? ?");


    int32_t rel = *reinterpret_cast<int32_t*>(secondary + 6);

    return *(QAngle*)(dwCSGOInput + rel);
}
struct Matrix4x4
{
    float m[4][4];
};

inline bool WorldToScreen(const Vector& pos, const Matrix4x4& matrix, ImVec2& out)
{
    const ImVec2 display = ImGui::GetIO().DisplaySize;
    if (display.x <= 0.f || display.y <= 0.f)
        return false;

    const float clip_x = pos.x * matrix.m[0][0] + pos.y * matrix.m[0][1] + pos.z * matrix.m[0][2] + matrix.m[0][3];
    const float clip_y = pos.x * matrix.m[1][0] + pos.y * matrix.m[1][1] + pos.z * matrix.m[1][2] + matrix.m[1][3];
    const float clip_w = pos.x * matrix.m[3][0] + pos.y * matrix.m[3][1] + pos.z * matrix.m[3][2] + matrix.m[3][3];

    if (clip_w < 0.001f)
        return false;

    const float inv_w = 1.f / clip_w;
    const float ndc_x = clip_x * inv_w;
    const float ndc_y = clip_y * inv_w;

    out.x = (display.x * 0.5f) * (1.f + ndc_x);
    out.y = (display.y * 0.5f) * (1.f - ndc_y);
    return true;
}

inline Matrix4x4& GetViewMatrix()
{
    static auto instr = FindSignature("client.dll",
                                      "48 8D 0D ? ? ? ? 48 C1 E0 06");


    // Resolve RIP-relative LEA
    uintptr_t dwViewMatrix = instr + 7 + *reinterpret_cast<int32_t*>(instr + 3);

    return *(Matrix4x4*)(dwViewMatrix);
}
inline uintptr_t& GetLocalPlayerPawn()
{
    // Primary signature → dwPrediction
    static auto pred = FindSignature("client.dll",
                                     "48 8D 05 ? ? ? ? C3 CC CC CC CC CC CC CC CC 40 53 56 41 54");
        static auto secondary = FindSignature("client.dll",
                                          "4C 39 B6 ? ? ? ? 74 ? 44 88 BE");


    // Resolve RIP-relative LEA
    uintptr_t dwPrediction = pred + 7 + *reinterpret_cast<int32_t*>(pred + 3);

    int32_t& rel = *reinterpret_cast<int32_t*>(secondary + 3);

    // Final offset (RVA)
    return *(uintptr_t*)(dwPrediction + rel);
}

inline uintptr_t& GetEntityList()
{
    static auto instr = FindSignature("client.dll",
                               "48 89 0D ? ? ? ? E9 ? ? ? ? CC");

    uintptr_t dwEntityList = instr + 7 + *reinterpret_cast<int32_t*>(instr + 3);

    return *(uintptr_t*)dwEntityList;
}

inline uintptr_t& GetBaseEntity(uintptr_t index)
{
    uintptr_t& listEntry = *reinterpret_cast<uintptr_t*>(GetEntityList() + (8 * ((index & 0x7FFF) >> 9)) + 16);
    uintptr_t& entity = *reinterpret_cast<uintptr_t*>(listEntry + 0x70 * (index & 0x1FF));

    return entity;
}
inline uintptr_t& GetNetworkGameClient()
{
    static auto instr = FindSignature("engine2.dll",
                                      "48 89 3D ? ? ? ? FF 87");

    uintptr_t dwNetworkGameClient = instr + 7 + *reinterpret_cast<int32_t*>(instr + 3);

    return *(uintptr_t*)(dwNetworkGameClient);
}
inline int32_t& GetNetworkGameClient_deltaTick()
{
    static auto instr = FindSignature("engine2.dll",
                                      "4C 8D B7 ? ? ? ? 4C 89 7C 24");

    // This pattern directly gives the offset (u4)
    return *reinterpret_cast<int32_t*>(instr + 3);
}

inline uintptr_t& GetGlobalVarsOffset()
{
    static auto instr = FindSignature("client.dll",
                                       "48 89 15 ? ? ? ? 48 89 42");

    // Resolve RIP-relative (same as dumper's ${'})
    // instr points to the start of "48 89 15"
    // displacement is at +3, instruction length is 7
    uintptr_t dwGlobalVars = instr + 7 + *reinterpret_cast<int32_t*>(instr + 3);

    return *(uintptr_t*)(dwGlobalVars);
}

inline uintptr_t& GetGameRulesOffset()
{
    static auto instr = FindSignature("client.dll",
                               "F6 C1 01 0F 85 ? ? ? ? 4C 8B 05 ? ? ? ? 4D 85");

    // The LEA/MOV is at offset +9 from the start of the pattern
    // "4C 8B 05 xx xx xx xx"
    uintptr_t dwGameRules = instr + 9 + 7 + *reinterpret_cast<int32_t*>(instr + 9 + 3);

    return *(uintptr_t*)(dwGameRules);
}

inline bool& IsRoundStart()
{
    return *(bool*)(GetGameRulesOffset() + runtime_cs2_dumper::C_CSGameRules::m_bFreezePeriod);
}
