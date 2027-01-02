#include "pch.h"

void bobhookangularX(safetyhook::Context& ctx)
{
    ctx.xmm0.f32[0] *= config::gameplay::viewmodel::scale_bob_x;
}
void bobhookangularY(safetyhook::Context& ctx)
{
    ctx.xmm0.f32[0] *= config::gameplay::viewmodel::scale_bob_y;
}

void bobhookangularZ(safetyhook::Context& ctx)
{
    ctx.xmm0.f32[0] *= config::gameplay::viewmodel::scale_bob_z;
}

Vector oldAngles;
void recoilhook1(safetyhook::Context& ctx)
{
    oldAngles.x = (*(Vector*)(ctx.rsi)).x;
    oldAngles.y = (*(Vector*)(ctx.rsi)).y;
    oldAngles.z = (*(Vector*)(ctx.rsi)).z;
}
void recoilhook2(safetyhook::Context& ctx)
{
    if (!config::gameplay::viewmodel::recoil)
    {
        (*(Vector*)(ctx.rsi)).x = oldAngles.x;
        (*(Vector*)(ctx.rsi)).y = oldAngles.y;
        (*(Vector*)(ctx.rsi)).z = oldAngles.z;
    }
}

void cameragrenaderemoval(safetyhook::Context& ctx)
{
    ctx.rax = 0;
}
void Extrapol(safetyhook::Context& ctx) //removes guessed positions
{
        *reinterpret_cast<float*>(convars::extrapolation_amount) = config::gameplay::extrapolation_amount;
    if (!config::gameplay::extrapolation)
            *reinterpret_cast<float*>(convars::extrapolation_amount) = 0;
}


void hooks::load()
{
    static auto bobhook1 = safetyhook::create_mid((void*)FindSignature("client.dll", signatures::bob1), bobhookangularX);
    static auto bobhook3 = safetyhook::create_mid((void*)FindSignature("client.dll", signatures::bob2), bobhookangularY);
    static auto bobhook2 = safetyhook::create_mid((void*)FindSignature("client.dll", signatures::bob3), bobhookangularZ);
    static auto recoil1 = safetyhook::create_mid((void*)FindSignature("client.dll", signatures::recoil1), recoilhook1);
    static auto recoil2 = safetyhook::create_mid((void*)FindSignature("client.dll", signatures::recoil2), recoilhook2);
    static auto cameragrenaderemovalhook = safetyhook::create_mid((void*)FindSignature("client.dll", signatures::cameragrenaderemoval), cameragrenaderemoval);
    static auto extrapolhook = safetyhook::create_mid((void*)FindSignature("client.dll", signatures::Extrapol), Extrapol);

    void** clientvtable = *(void***)cs2_sdk::offsets::interfaces::g_client;

    static auto GetViewModelOffsetHook = safetyhook::create_inline(
        (void*)FindSignature("client.dll", signatures::GetViewModelOffsets),
        (void*)hkGetViewModelOffset);
    GetViewModelOffset = GetViewModelOffsetHook.original<void(__fastcall*)(__int64, Vector* viewmodelOffsets,
                                                                           float* viewmodelFov)>();
    static auto RenderCrosshairHook = safetyhook::create_inline(
        (void*)FindSignature("client.dll", signatures::RenderCrosshair),
        (void*)hkRenderCrosshair);
    RenderCrosshair = RenderCrosshairHook.original<char(__fastcall*)(float* a1)>();

    static auto CalcSniperSensHook = safetyhook::create_inline(
        (void*)FindSignature("client.dll", signatures::CalcSniperSens),
        (void*)hkCalcSniperSens);
    CalcSniperSens = CalcSniperSensHook.original<void(__fastcall*)(__int64)>();

    static auto CalcViewModelHook = safetyhook::create_inline(
        (void*)FindSignature("client.dll", signatures::CalcViewModel),
        (void*)hkCalcViewModel);
    CalcViewModel = CalcViewModelHook.original<bool(__fastcall*)(__int64, Vector*, Vector*)>();

    static auto InterpolateEntitiesHook = safetyhook::create_inline(
        (void*)FindSignature("client.dll", signatures::InterpolateEntities),
        (void*)hkInterpolateEntities);
    InterpolateEntities = InterpolateEntitiesHook.original<void(__fastcall*)(unsigned int a1, float a2)>();

    static auto DrawScopeHook = safetyhook::create_inline(
        (void*)FindSignature("client.dll", signatures::DrawScope),
        (void*)hkDrawScope);
    DrawScope = DrawScopeHook.original<__int64(__fastcall*)(__int64, void*)>();

    static auto RenderGameHook = safetyhook::create_inline(
        (void*)FindSignature("engine2.dll", signatures::RenderGame),
        (void*)hkRenderGame);
    RenderGame = RenderGameHook.original<__int64(__fastcall*)(unsigned __int64 a1, unsigned __int64 a2)>();

    static auto OverrideViewHook = safetyhook::create_inline(
        (void*)FindSignature("client.dll", signatures::OverrideView),
        (void*)hkOverrideView);
    OverrideView = OverrideViewHook.original<void(__fastcall*)(__int64, __int64)>();

    static auto CanDrawCrosshairHook = safetyhook::create_inline(
        (void*)FindSignature("client.dll", signatures::CanDrawCrosshair),
        (void*)hkCanDrawCrosshair);
    CanDrawCrosshair = CanDrawCrosshairHook.original<bool(__fastcall*)(__int64)>();

    static auto InitParticlesHook = safetyhook::create_inline(
        (void*)FindSignature("particles.dll", signatures::InitParticles),
        (void*)hkInitParticles);
    InitParticles = InitParticlesHook.original<__int64(__fastcall*)(__int64, unsigned int, unsigned int, __int64, int, char)>();

    static auto ProcessInputHook = safetyhook::create_inline(
        (void*)FindSignature("client.dll", signatures::ProcessInput),
        (void*)hkProcessInput);
    ProcessInput = ProcessInputHook.original<bool(__fastcall*)(CCSGOInput*, int, CUserCmd*)>();

    static auto SetModelHook = safetyhook::create_inline(
        (void*)FindSignature("client.dll", signatures::SetModel),
        (void*)hkSetModel);
    SetModel = SetModelHook.original<__int64(__fastcall*)(__int64, const char*)>();

        static auto create_psHook = safetyhook::create_inline(
        (void*)FindSignature("rendersystemdx11.dll", signatures::create_ps),
        (void*)hk_create_ps);
    create_ps = create_psHook.original<uint32_t(__fastcall*)(shader_object* shader, const uint8_t* code, int32_t size)>();


    static auto UpdateSubClassHook = safetyhook::create_inline(
        (void*)FindSignature("client.dll", signatures::UpdateSubClass),
        (void*)hkUpdateSubClass);
    UpdateSubClass = UpdateSubClassHook.original<void(__fastcall*)(uintptr_t a1)>();

    static auto SetBodyGroupHook = safetyhook::create_inline(
        (void*)FindSignature("client.dll", signatures::SetBodyGroup),
        (void*)hkSetBodyGroup);
    SetBodyGroup = SetBodyGroupHook.original<void(__fastcall*)(__int64, int, int)>();

    static auto ConstructPaintKitInstanceHook = safetyhook::create_inline(
        (void*)FindSignature("client.dll", signatures::ConstructPaintKitInstance),
        (void*)hkConstructPaintKitInstance);
    ConstructPaintKitInstance = ConstructPaintKitInstanceHook.original<CPaintKit*(__fastcall*)(__int64, int)>();

    static auto ConstructPaintKitInstance2Hook = safetyhook::create_inline(
        (void*)FindSignature("client.dll", signatures::ConstructPaintKitInstance2),
        (void*)hkConstructPaintKitInstance2);
    ConstructPaintKitInstance2 = ConstructPaintKitInstance2Hook.original<CPaintKit*(__fastcall*)(__int64)>();

    static auto GetModelPathHook = safetyhook::create_inline(
        (void*)FindSignature("client.dll", signatures::GetModelPath),
        (void*)hkGetModelPath);
    GetModelPath = GetModelPathHook.original<const char**(__fastcall*)(__int64, const char**)>();

    static auto RegerateweaponskinsHook = safetyhook::create_inline(
        (void*)FindSignature("client.dll", signatures::Regenerateweaponskins),
        (void*)hkRegerateweaponskins);
    Regerateweaponskins = RegerateweaponskinsHook.original<__int64 (*)()>();

    static auto CreateParticleEffectHook = safetyhook::create_inline(
        (void*)FindSignature("client.dll", signatures::CreateParticleEffect),
        (void*)hkCreateParticleEffect);
    CreateParticleEffect = CreateParticleEffectHook.original<__int64(__fastcall*)(__int64, unsigned int*, const char*, int, __int64, __int64, __int64, int)>();


    static auto SetParticleControlPointHook = safetyhook::create_inline(
        (void*)FindSignature("client.dll", signatures::SetParticleControlPoint),
        (void*)hkSetParticleControlPoint);
    SetParticleControlPoint = SetParticleControlPointHook.original<__int64(__fastcall*)(__int64, unsigned int, int, __int64, int)>();

    static auto GetParticleManagerHook = safetyhook::create_inline(
        (void*)FindSignature("client.dll", signatures::GetParticleManager),
        (void*)hkGetParticleManager);
    GetParticleManager = GetParticleManagerHook.original<__int64& (*)()>();

    static auto RemoveParticleHook = safetyhook::create_inline(
        (void*)FindSignature("client.dll", signatures::RemoveParticle),
        (void*)hkRemoveParticle);
    RemoveParticle = RemoveParticleHook.original<void(__fastcall*)(__int64, __int64, unsigned char, char)>();

    static auto CanViewModelRainHook = safetyhook::create_inline(
        (void*)FindSignature("client.dll", signatures::CanViewModelRain),
        (void*)hkCanViewModelRain);
    CanViewModelRain = CanViewModelRainHook.original<char(__fastcall*)(__int64)>();

    static auto PlaysoundHook = safetyhook::create_inline(
        (void*)FindSignature("soundsystem.dll", signatures::Playsound),
        (void*)hkPlaysound);
    Playsound = PlaysoundHook.original<void(__fastcall*)(const char*)>();
    
    static auto GetSfxHook = safetyhook::create_inline(
        (void*)FindSignature("soundsystem.dll", signatures::GetSfx),
        (void*)hkGetSfx);
    GetSfx = GetSfxHook.original<void* (__fastcall*)(__int64 a1, const char* a2, __int64 a3, unsigned __int8 a4)>();
    
    static auto CreateDecalHook = safetyhook::create_inline(
        (void*)FindSignature("client.dll", signatures::CreateDecal),
        (void*)hkCreateDecal);
    CreateDecal = CreateDecalHook.original<__int64(__fastcall*)(__int64, __int64)>();

    static auto CameraGrenade1Hook = safetyhook::create_inline(
        (void*)FindSignature("client.dll", signatures::CameraGrenade1),
        (void*)hkCameraGrenade1);
    CameraGrenade1 = CameraGrenade1Hook.original<void(__fastcall*)(__int64 a1)>();

    static auto TrajLineHook = safetyhook::create_inline(
        (void*)FindSignature("client.dll", signatures::TrajLine),
        (void*)hkTrajLine);
    TrajLine = TrajLineHook.original<__int64(__fastcall*)(__int64 a1, unsigned __int64* a2)>();



    static auto TrajHook = safetyhook::create_inline(
        (void*)FindSignature("client.dll", signatures::Traj),
        (void*)hkTraj);
    Traj = TrajHook.original<void(__fastcall*)(__int64 a1, __int64 a2, __int64 a3)>();

    static auto PhysicsSolveHook = safetyhook::create_inline(
        (void*)FindSignature("vphysics2.dll", signatures::PhysicsSolve),
        (void*)hkPhysicsSolve);
    PhysicsSolve = PhysicsSolveHook.original<__int64(__fastcall*)(__int64, __int64, char, __int64)>();

    static auto setsndmixerHook = safetyhook::create_inline(
        (void*)FindSignature("soundsystem.dll", signatures::setsndmixer),
        (void*)hksetsndmixer);
    setsndmixer = setsndmixerHook.original<void(__fastcall*)(const char*, const char*, float, __int64)>();

    static auto StopAllSoundsHook = safetyhook::create_inline(
        (void*)FindSignature("soundsystem.dll", signatures::StopAllSounds),
        (void*)hkStopAllSounds);
    StopAllSounds = StopAllSoundsHook.original<void (*)()>();

    static auto UpdateAnimGraph2Hook = safetyhook::create_inline(
        (void*)FindSignature("client.dll", signatures::UpdateAnimGraph2),
        (void*)hkUpdateAnimGraph2);
    UpdateAnimGraph2 = UpdateAnimGraph2Hook.original<__int64(__fastcall*)(__int64, unsigned int)>();

    static auto LegsHook = safetyhook::create_inline(
        (void*)FindSignature("client.dll", signatures::DrawLegs),
        (void*)hkLegs);
    Legs = LegsHook.original<void(__fastcall*)(__int64*, __int64*, __int64, __int64, __int64)>();

    static auto SetAttributeNameHook = safetyhook::create_inline(
        (void*)FindSignature("client.dll", signatures::SetAttributeName),
        (void*)hkSetAttributeName);
    SetAttributeName = SetAttributeNameHook.original<void (*)(__int64, const char*, float)>();

    static auto SceneNodesHook = safetyhook::create_inline(
        (void*)FindSignature("worldrenderer.dll", signatures::SceneNode),
        (void*)hkSceneNodes);
    SceneNodes = SceneNodesHook.original<void(__fastcall*)(int**, __int64, __int64)>();

    static auto PostDataUpdateHook = safetyhook::create_inline(
        (void*)FindSignature("client.dll", signatures::PostDataUpdate),
        (void*)hkPostDataUpdate);
    PostDataUpdate = PostDataUpdateHook.original<void(__fastcall*)(__int64, unsigned int)>();

    static auto DemoStartHook = safetyhook::create_inline(
        (void*)FindSignature("engine2.dll", signatures::DemoStart),
        (void*)hkDemoStart);
    DemoStart = DemoStartHook.original<__int64(__fastcall*)(__int64, const char*, char, void*)>();

    static auto DemoFileEndHook = safetyhook::create_inline(
        (void*)FindSignature("engine2.dll", signatures::DemoEnd),
        (void*)hkDemoFileEnd);
    DemoFileEnd = DemoFileEndHook.original<__int64(__fastcall*)(__int64, __int64, __int64)>();

    static auto LoadLightmapHook = safetyhook::create_inline(
        (void*)FindSignature("worldrenderer.dll", signatures::LoadLightmap),
        (void*)hkLoadLightmap);
    LoadLightmap = LoadLightmapHook.original<__int64(__fastcall*)(void*, __int64, char)>();
    
    static auto UpdateWorldHook = safetyhook::create_inline(
        (void*)FindSignature("client.dll", signatures::UpdateWorld),
        (void*)hkUpdateWorld);
    UpdateWorld = UpdateWorldHook.original<__int64(__fastcall*)(__int64, __int64)>();
    
    static auto GetFogHook = safetyhook::create_inline(
        (void*)FindSignature("scenesystem.dll", signatures::GetFog),
        (void*)hkGetFog);
    GetFog = GetFogHook.original<__int64(__fastcall*)(float*, __m128*, bool, bool, float*)>();

    static auto GetSkyBoxFogHook = safetyhook::create_inline(
        (void*)FindSignature("scenesystem.dll", signatures::GetSkyBoxFog),
        (void*)hkGetSkyBoxFog);
    GetSkyBoxFog = GetSkyBoxFogHook.original<__int64(__fastcall*)(
        __int64 a1,
        __int64 a2,
        unsigned int* a3,
        __int64 a4,
        float* a5,
        __int64 a6,
        float a7,
        int a8,
        int a9,
        void* a10,
        unsigned __int8* a11)>();
        
        static auto SwitchToLeftHandHook = safetyhook::create_inline(
        (void*)FindSignature("client.dll", signatures::SwitchToLeftHand),
        (void*)hkSwitchToLeftHand);
    SwitchToLeftHand = SwitchToLeftHandHook.original<__int64(__fastcall*)()>();

            static auto SwitchToRightHandHook = safetyhook::create_inline(
        (void*)FindSignature("client.dll", signatures::SwitchToRightHand),
        (void*)hkSwitchToRightHand);
    SwitchToRightHand = SwitchToRightHandHook.original<__int64(__fastcall*)()>();

static auto CBufferString_InsertHook = safetyhook::create_inline(
        (void*)GetProcAddress(
            GetModuleHandleW(L"tier0.dll"),
            "?Insert@CBufferString@@QEAAPEBDHPEBDH_N@Z"),
        (void*)hkCBufferString_Insert);
    CBufferString_Insert = CBufferString_InsertHook.original<__int64*(__fastcall*)(__int64*, int, const char*, int, bool)>();

    static auto CBufferString_SetExtensionHook = safetyhook::create_inline(
        (void*)GetProcAddress(
            GetModuleHandleW(L"tier0.dll"),
            "?SetExtension@CBufferString@@QEAAPEBDPEBD_N@Z"),
        (void*)hkCBufferString_SetExtension);
    CBufferString_SetExtension = CBufferString_SetExtensionHook.original<__int64*(__fastcall*)(__int64*, const char*, bool)>();

    static auto CBufferString_PurgeHook = safetyhook::create_inline(
        (void*)GetProcAddress(
            GetModuleHandleW(L"tier0.dll"),
            "?Purge@CBufferString@@QEAAXH@Z"),
        (void*)hkCBufferString_Purge);
    CBufferString_Purge = CBufferString_PurgeHook.original<void(__fastcall*)(__int64*, int)>();

        static auto BuildFlagBitmaskHook = safetyhook::create_inline(
        (void*)FindSignature("client.dll", signatures::BuildFlagBitmask),
        (void*)optimized_BuildFlagBitmask);

                static auto MainLoopHook = safetyhook::create_inline(
            (void*)FindSignature("engine2.dll", signatures::MainLoop),
            (void*)hkMainLoop);
        MainLoop = MainLoopHook.original<void(__fastcall*)(__int64 a1, __int64 a2, __int64 a3, __int64 a4)>();


    av_malloc = (void* (*)(size_t))GetProcAddress(GetModuleHandleA("libavutil-56.dll"), "av_malloc");
    av_free = (void (*)(void*))GetProcAddress(GetModuleHandleA("libavutil-56.dll"), "av_free");

        static auto initFilterHook = safetyhook::create_inline(
        (void*)FindSignature("libavutil-56.dll", signatures::InitFilter),
        (void*)optimizedInitFilter);
    initFilter = initFilterHook.original<int (*)(int16_t**, int32_t**, int*, int, int, int, int,
                                                 int, int, int, void*, void*, double*, int, int)>();

        static auto CrosshairHk = safetyhook::create_inline(
        (void*)FindSignature("client.dll", signatures::Crosshair),
        (void*)Crosshairhook);
    Crosshair = CrosshairHk.original<double(__fastcall*)(__int64 a1)>();

            static auto CleanUpHk = safetyhook::create_inline(
        (void*)FindSignature("tier0.dll", signatures::CleanUp),
        (void*)hkCleanUp);
    CleanUp = CleanUpHk.original<__int64(__fastcall*)(void* a1)>();

                static auto CleanUpHk2 = safetyhook::create_inline(
        (void*)FindSignature("animationsystem.dll", signatures::CleanUp2),
        (void*)hkCleanUp2);
    CleanUp2 = CleanUpHk2.original<void(__fastcall*)(__int64** a1)>();


        static auto ThreadNanoSleepHook = safetyhook::create_inline(
        (void*)GetProcAddress(
            GetModuleHandleW(L"tier0.dll"),
            "ThreadNanoSleep"),
        (void*)hkThreadNanoSleep);
    ThreadNanoSleep = ThreadNanoSleepHook.original<uint64_t(__fastcall*)(uint32_t)>();

    static auto SetWindowRelativeMouseModeHook = safetyhook::create_inline(
        (void*)GetProcAddress(
            GetModuleHandleW(L"SDL3.dll"),
            "SDL_SetWindowRelativeMouseMode"),
        (void*)hkSetWindowRelativeMouseMode);
    SetWindowRelativeMouseMode = SetWindowRelativeMouseModeHook.original<__int64(__fastcall*)(void*, bool)>();

    static auto FrameStageNotifyHook = safetyhook::create_inline(
        (void*)(uintptr_t)clientvtable[36],
        (void*)hkFrameStageNotify);

    FrameStageNotify = FrameStageNotifyHook.original<void(__fastcall*)(void*, int)>();


}