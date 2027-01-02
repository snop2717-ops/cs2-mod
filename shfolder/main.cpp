#include "pch.h"
#include "GameOvelayRenderer64dll.h"

#include <windows.h>

extern "C"
{
    struct GameOverlayRenderer64_dll
    {
        HMODULE dllHandle;
        FARPROC OrignalBOverlayNeedsPresent;
        FARPROC OrignalIsOverlayEnabled;
        FARPROC OrignalOverlayHookD3D3;
        FARPROC OrignalSetNotificationInset;
        FARPROC OrignalSetNotificationPosition;
        FARPROC OrignalSteamOverlayIsUsingGamepad;
        FARPROC OrignalSteamOverlayIsUsingKeyboard;
        FARPROC OrignalSteamOverlayIsUsingMouse;
        FARPROC OrignalValveHookScreenshots;
        FARPROC OrignalValveIsScreenshotsHooked;
        FARPROC OrignalVulkanSteamOverlayDestroySwapChain;
        FARPROC OrignalVulkanSteamOverlayPresent;
        FARPROC OrignalVulkanSteamOverlayProcessCapturedFrame;
        FARPROC OrignalVulkanSteamOverlayProcessSharedPlanarFrame;
        FARPROC OrignalVulkanSteamOverlaySetWindowType;

    } GameOverlayRenderer64;

    extern "C" void FakeBOverlayNeedsPresent();
    extern "C" void FakeIsOverlayEnabled();
    extern "C" void FakeOverlayHookD3D3();
    extern "C" void FakeSetNotificationInset();
    extern "C" void FakeSetNotificationPosition();
    extern "C" void FakeSteamOverlayIsUsingGamepad();
    extern "C" void FakeSteamOverlayIsUsingKeyboard();
    extern "C" void FakeSteamOverlayIsUsingMouse();
    extern "C" void FakeValveHookScreenshots();
    extern "C" void FakeValveIsScreenshotsHooked();
    extern "C" void FakeVulkanSteamOverlayDestroySwapChain();
    extern "C" void FakeVulkanSteamOverlayPresent();
    extern "C" void FakeVulkanSteamOverlayProcessCapturedFrame();
    extern "C" void FakeVulkanSteamOverlayProcessSharedPlanarFrame();
    extern "C" void FakeVulkanSteamOverlaySetWindowType();
}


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


DWORD WINAPI main(LPVOID hModule)
{
    if (GetCurrentProcessName().contains(L"cs2.exe"))
    {
        // enableconsole();
        sound_swap::table();

        vmp_virtualprotect_check_disable();
        for (int i = 0; i < 11; i++) // init if not
            config::graphics::shadercount[i] = config::graphics::shaderconfig();

        cs2_sdk::offsets::loaddlls();
        cs2_sdk::offsets::loadinterfaces();

                convars::init();

        hooks::load();

        config::load();
        config::save();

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
        LoadLibrary("avutil-56.dll");

        std::filesystem::path fullPath = std::filesystem::path(GetSteamPath()) / "GameOverlayRenderer64_original.dll";
        if (!std::filesystem::exists(fullPath))
        {
            steam::save(GetSteamPath());
        }

                std::string GameOverlay64OrigPath = GetSteamPath() + "\\GameOverlayRenderer64_original.dll";

                GameOverlayRenderer64.dllHandle = LoadLibrary(GameOverlay64OrigPath.c_str());

        if (!GameOverlayRenderer64.dllHandle)
        {
            MessageBoxW(nullptr, L"Cannot load original GameOverlayRenderer64.dll library", L"Proxy", MB_ICONERROR);
            ExitProcess(0);
        }

        GameOverlayRenderer64.OrignalBOverlayNeedsPresent = GetProcAddress(GameOverlayRenderer64.dllHandle, "BOverlayNeedsPresent");
        GameOverlayRenderer64.OrignalIsOverlayEnabled = GetProcAddress(GameOverlayRenderer64.dllHandle, "IsOverlayEnabled");
        GameOverlayRenderer64.OrignalOverlayHookD3D3 = GetProcAddress(GameOverlayRenderer64.dllHandle, "OverlayHookD3D3");
        GameOverlayRenderer64.OrignalSetNotificationInset = GetProcAddress(GameOverlayRenderer64.dllHandle, "SetNotificationInset");
        GameOverlayRenderer64.OrignalSetNotificationPosition = GetProcAddress(GameOverlayRenderer64.dllHandle, "SetNotificationPosition");
        GameOverlayRenderer64.OrignalSteamOverlayIsUsingGamepad = GetProcAddress(GameOverlayRenderer64.dllHandle, "SteamOverlayIsUsingGamepad");
        GameOverlayRenderer64.OrignalSteamOverlayIsUsingKeyboard = GetProcAddress(GameOverlayRenderer64.dllHandle, "SteamOverlayIsUsingKeyboard");
        GameOverlayRenderer64.OrignalSteamOverlayIsUsingMouse = GetProcAddress(GameOverlayRenderer64.dllHandle, "SteamOverlayIsUsingMouse");
        GameOverlayRenderer64.OrignalValveHookScreenshots = GetProcAddress(GameOverlayRenderer64.dllHandle, "ValveHookScreenshots");
        GameOverlayRenderer64.OrignalValveIsScreenshotsHooked = GetProcAddress(GameOverlayRenderer64.dllHandle, "ValveIsScreenshotsHooked");
        GameOverlayRenderer64.OrignalVulkanSteamOverlayDestroySwapChain = GetProcAddress(GameOverlayRenderer64.dllHandle, "VulkanSteamOverlayDestroySwapChain");
        GameOverlayRenderer64.OrignalVulkanSteamOverlayPresent = GetProcAddress(GameOverlayRenderer64.dllHandle, "VulkanSteamOverlayPresent");
        GameOverlayRenderer64.OrignalVulkanSteamOverlayProcessCapturedFrame = GetProcAddress(GameOverlayRenderer64.dllHandle, "VulkanSteamOverlayProcessCapturedFrame");
        GameOverlayRenderer64.OrignalVulkanSteamOverlayProcessSharedPlanarFrame = GetProcAddress(GameOverlayRenderer64.dllHandle, "VulkanSteamOverlayProcessSharedPlanarFrame");
        GameOverlayRenderer64.OrignalVulkanSteamOverlaySetWindowType = GetProcAddress(GameOverlayRenderer64.dllHandle, "VulkanSteamOverlaySetWindowType");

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