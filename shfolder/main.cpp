#include "pch.h"
#include "weather_particles.h"
#include "GameOvelayRenderer64dll.h"

#define FUNCTION_COUNT 13

extern "C" uintptr_t functions[FUNCTION_COUNT] = { 0 };
std::string functionNames[] = {
    "BOverlayNeedsPresent",
    "IsOverlayEnabled",
    "OverlayHookD3D3",
    "SetNotificationInset",
    "SetNotificationPosition",
    "SteamOverlayIsUsingGamepad",
    "SteamOverlayIsUsingKeyboard",
    "SteamOverlayIsUsingMouse",
    "ValveHookScreenshots",
    "ValveIsScreenshotsHooked",
    "VulkanSteamOverlayPresent",
    "VulkanSteamOverlayProcessCapturedFrame",
    "VulkanSteamOverlaySetWindowType"
};

// [index: 000] [ordinal: 001] BOverlayNeedsPresent
#pragma comment(linker, "/EXPORT:BOverlayNeedsPresent=func_d6551f25fd594db1bbfce182b4efe111,@1")
extern "C" void func_d6551f25fd594db1bbfce182b4efe111();

// [index: 001] [ordinal: 002] IsOverlayEnabled
#pragma comment(linker, "/EXPORT:IsOverlayEnabled=func_4b8c64fd469b4207ae72f99f784c4d63,@2")
extern "C" void func_4b8c64fd469b4207ae72f99f784c4d63();

// [index: 002] [ordinal: 003] OverlayHookD3D3
#pragma comment(linker, "/EXPORT:OverlayHookD3D3=func_2ab42ce6445f402da6d2162fb2e629e7,@3")
extern "C" void func_2ab42ce6445f402da6d2162fb2e629e7();

// [index: 003] [ordinal: 004] SetNotificationInset
#pragma comment(linker, "/EXPORT:SetNotificationInset=func_55dcfd7c93b74b25a4e016f7ed813a14,@4")
extern "C" void func_55dcfd7c93b74b25a4e016f7ed813a14();

// [index: 004] [ordinal: 005] SetNotificationPosition
#pragma comment(linker, "/EXPORT:SetNotificationPosition=func_91e90a8d8e8949c5bc129fd7ef2f518d,@5")
extern "C" void func_91e90a8d8e8949c5bc129fd7ef2f518d();

// [index: 005] [ordinal: 006] SteamOverlayIsUsingGamepad
#pragma comment(linker, "/EXPORT:SteamOverlayIsUsingGamepad=func_5993c4c808a04be8ae8b02029e362e03,@6")
extern "C" void func_5993c4c808a04be8ae8b02029e362e03();

// [index: 006] [ordinal: 007] SteamOverlayIsUsingKeyboard
#pragma comment(linker, "/EXPORT:SteamOverlayIsUsingKeyboard=func_f9e7548afbc54e23b6e198e1b1af29a2,@7")
extern "C" void func_f9e7548afbc54e23b6e198e1b1af29a2();

// [index: 007] [ordinal: 008] SteamOverlayIsUsingMouse
#pragma comment(linker, "/EXPORT:SteamOverlayIsUsingMouse=func_83d3a44dc575403ebdc94bc1dc79f7aa,@8")
extern "C" void func_83d3a44dc575403ebdc94bc1dc79f7aa();

// [index: 008] [ordinal: 009] ValveHookScreenshots
#pragma comment(linker, "/EXPORT:ValveHookScreenshots=func_aee3cdcb844644a3b864b0a1b368456c,@9")
extern "C" void func_aee3cdcb844644a3b864b0a1b368456c();

// [index: 009] [ordinal: 010] ValveIsScreenshotsHooked
#pragma comment(linker, "/EXPORT:ValveIsScreenshotsHooked=func_1c53de736d7e41a9a20ab0ac70943a68,@10")
extern "C" void func_1c53de736d7e41a9a20ab0ac70943a68();

// [index: 010] [ordinal: 011] VulkanSteamOverlayPresent
#pragma comment(linker, "/EXPORT:VulkanSteamOverlayPresent=func_c5d7882874964be9905e96881a7aae45,@11")
extern "C" void func_c5d7882874964be9905e96881a7aae45();

// [index: 011] [ordinal: 012] VulkanSteamOverlayProcessCapturedFrame
#pragma comment(linker, "/EXPORT:VulkanSteamOverlayProcessCapturedFrame=func_7815d7f5cc404f6db7466cb7ed39fb12,@12")
extern "C" void func_7815d7f5cc404f6db7466cb7ed39fb12();

// [index: 012] [ordinal: 013] VulkanSteamOverlaySetWindowType
#pragma comment(linker, "/EXPORT:VulkanSteamOverlaySetWindowType=func_8d846f01399e44b3859ebd188b1adfad,@13")
extern "C" void func_8d846f01399e44b3859ebd188b1adfad();


void vmp_virtualprotect_check_disable()
{
    DWORD old_protect = 0;
    auto ntdll = GetModuleHandleA("ntdll.dll");
#if _WIN64
    BYTE callcode = ((BYTE*)GetProcAddress(ntdll, "NtQuerySection"))[4] - 1;
    BYTE restore[] = { 0x4C, 0x8B, 0xD1, 0xB8, callcode };
#else
    BYTE callcode = ((BYTE*)GetProcAddress(ntdll, "NtQuerySection"))[1] - 1;
    BYTE restore[] = { 0xB8, callcode, 0x00, 0x00, 0x00 };
#endif
    auto nt_vp = (BYTE*)GetProcAddress(ntdll, "NtProtectVirtualMemory");
    VirtualProtect(nt_vp, sizeof(restore), PAGE_EXECUTE_READWRITE, &old_protect);
    memcpy(nt_vp, restore, sizeof(restore));
    VirtualProtect(nt_vp, sizeof(restore), old_protect, &old_protect);
}

std::wstring GetCurrentProcessName()
{
    wchar_t path[MAX_PATH];
    GetModuleFileNameW(NULL, path, MAX_PATH);

    return std::wstring(path);
}

inline void enableconsole()
{
    AllocConsole();

    freopen("CONOUT$", "w", stdout);
    freopen("CONOUT$", "w", stderr);
    freopen("CONIN$", "r", stdin);
}

std::vector<std::string> strCustomPlayers;
void LoadCustomModels(const char* path)
{
    std::error_code ec;

    for (const auto& entry : std::filesystem::recursive_directory_iterator(path, std::filesystem::directory_options::skip_permission_denied, ec))
    {
        std::string modelPath = entry.path().generic_string();

        // Find "game/csgo/"
        const std::string csgoPath = "game/csgo/";
        const size_t pos = modelPath.find(csgoPath);

        if (pos != std::string::npos)
        {
            modelPath.erase(0, pos + csgoPath.length());
        }

        // Remove "_c" from the end
        if (modelPath.ends_with("_c"))
            modelPath.erase(modelPath.size() - 2);

        if (modelPath.ends_with(".vmdl") && !modelPath.contains("hitbox"))
        {
            std::replace(modelPath.begin(), modelPath.end(), '\\', '/');

            strCustomPlayers.push_back(std::move(modelPath));

            kAgents.push_back(strCustomPlayers[strCustomPlayers.size() - 1].c_str());
            string_hashes::kAgents.push_back(fnv1a_64(strCustomPlayers[strCustomPlayers.size() - 1].c_str()));
        }
    }
}
std::vector<std::string> strCustomWeather;

void LoadCustomWeather(const char* path)
{
    strCustomWeather.clear();
    config::graphics::weathers.clear();

    std::error_code ec;
    const std::string target = "particles/";

    for (const auto& entry : std::filesystem::recursive_directory_iterator(
             path, std::filesystem::directory_options::skip_permission_denied, ec))
    {
        if (!entry.is_regular_file(ec))
            continue;

        std::string modelPath = entry.path().generic_string();

        // Case-insensitive search for "particles/"
        auto it = std::search(
            modelPath.begin(), modelPath.end(),
            target.begin(), target.end(),
            [](char ch1, char ch2)
            {
                return std::tolower(static_cast<unsigned char>(ch1)) == std::tolower(static_cast<unsigned char>(ch2));
            });

        // Erase everything BEFORE "particles/", keeping "particles/..."
        if (it != modelPath.end())
        {
            modelPath.erase(modelPath.begin(), it);
        }

        // Remove "_c" from the end
        if (modelPath.ends_with("_c"))
        {
            modelPath.erase(modelPath.size() - 2);
        }

        if (modelPath.ends_with(".vpcf"))
        {
            std::replace(modelPath.begin(), modelPath.end(), '\\', '/');
            strCustomWeather.push_back(std::move(modelPath));
        }
    }

    config::graphics::weathers.reserve(strCustomWeather.size() + 1);
    for (const auto& weather : strCustomWeather)
    {
        config::graphics::weathers.push_back(weather.c_str());
    }
}
inline void PrecacheResource(const char* Resource)
{
    CBufferString custommodel;

    hooks::CBufferString_Insert(
        (__int64*)&custommodel,
        0,
        Resource,
        -1,
        false);
    hooks::Precache(
        (__int64*)cs2_sdk::offsets::interfaces::g_resource,
        (__int64)&custommodel,
        "");
}


DWORD WINAPI main(LPVOID hModule)
{
    if (GetCurrentProcessName().contains(L"cs2.exe"))
    {
        //enableconsole();
        vmp_virtualprotect_check_disable();

        for (int i = 0; i < 11; i++) // init if not
            config::graphics::shadercount[i] = config::graphics::shaderconfig();

        cs2_sdk::offsets::loaddlls();
        cs2_sdk::offsets::loadinterfaces();

        hooks::load();
        convars::init();

        config::load();
        config::save();
 
        std::string hm_ag2 = GetcsgoPath() + "\\agents\\models";
        std::string weather_particles = GetcsgoPath() + "\\particles";

        LoadCustomModels(hm_ag2.c_str());
        LoadCustomWeather(weather_particles.c_str());

        config::graphics::weathers.push_back("particles/rain_fx/rain_volume_vanity.vpcf");

        for (auto& realagent : kRealAgents)
        {
            kAgents.push_back(realagent);
            string_hashes::kAgents.push_back(fnv1a_64(realagent));
        }

        while (kiero::init(kiero::RenderType::D3D11) != kiero::Status::Success)
            Sleep(1);

        while (true)
        {
            if (GetAsyncKeyState(VK_MENU) & 0x8000)
            {
                impl::d3d11::init();
               break;
            }
            Sleep(1);
        }
    }
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call,
    LPVOID lpReserved)
{
    switch (ul_reason_for_call)
    {
    case DLL_PROCESS_ATTACH:
    {
        DisableThreadLibraryCalls(hModule);
        steam::save(GetSteamPath());

        std::string weather_particles = GetcsgoPath() + "\\particles";
        particles::save(weather_particles);

        std::string GameOverlay64OrigPath = GetSteamPath() + "\\GameOverlayRenderer64_original.dll";
        auto moduleHandle = LoadLibrary(GameOverlay64OrigPath.c_str());
        if (moduleHandle != nullptr)
        {
            for (auto i = 0; i < FUNCTION_COUNT; i++)
            {
                auto address = GetProcAddress(moduleHandle, functionNames[i].c_str());
                functions[i] = reinterpret_cast<uintptr_t>(address);
            }
        }

        QueueUserWorkItem(
            [](LPVOID param) -> DWORD
            {
                main(param);
                return 0;
            },
            hModule,
            WT_EXECUTEDEFAULT);
        break;
    }
    case DLL_PROCESS_DETACH:
        exit(-1);
        break;
    }
    return TRUE;
}
