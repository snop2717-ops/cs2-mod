#include "pch.h"

void hooks::load()
{
    void** clientvtable = *(void***)cs2_sdk::offsets::interfaces::g_client;

    MH_CreateHook((void*)FindSignature("client.dll", signatures::GetViewModelOffsets), hkGetViewModelOffset, (void**)&GetViewModelOffset);
    MH_CreateHook((void*)FindSignature("client.dll", signatures::CalcSniperSens), hkCalcSniperSens, (void**)&CalcSniperSens);
    MH_CreateHook((void*)FindSignature("client.dll", signatures::CalcViewModel), hkCalcViewModel, (void**)&CalcViewModel);
    MH_CreateHook((void*)FindSignature("client.dll", signatures::DrawScope), hkDrawScope, (void**)&DrawScope);
    MH_CreateHook((void*)FindSignature("client.dll", signatures::OverrideView), hkOverrideView, (void**)&OverrideView);
    MH_CreateHook((void*)FindSignature("client.dll", signatures::CanDrawCrosshair), hkCanDrawCrosshair, (void**)&CanDrawCrosshair);
    MH_CreateHook((void*)FindSignature("particles.dll", signatures::InitParticles), hkInitParticles, (void**)&InitParticles);
    MH_CreateHook((void*)FindSignature("client.dll", signatures::ProcessInput), hkProcessInput, (void**)&ProcessInput);
    MH_CreateHook((void*)FindSignature("client.dll", signatures::SetModel), hkSetModel, (void**)&SetModel);
    MH_CreateHook((void*)FindSignature("client.dll", signatures::UpdateSubClass), hkUpdateSubClass, (void**)&UpdateSubClass);
    MH_CreateHook((void*)FindSignature("client.dll", signatures::SetBodyGroup), hkSetBodyGroup, (void**)&SetBodyGroup);
    MH_CreateHook((void*)FindSignature("client.dll", signatures::GetConvar), hkgetconvar, (void**)&getconvar);
    MH_CreateHook((void*)FindSignature("engine2.dll", signatures::GetConvar2), hkgetconvar2, (void**)&getconvar2);
    MH_CreateHook((void*)FindSignature("soundsystem.dll", signatures::GetConvar3), hkgetconvar3, (void**)&getconvar3);
    MH_CreateHook((void*)FindSignature("client.dll", signatures::ConstructPaintKitInstance), hkConstructPaintKitInstance, (void**)&ConstructPaintKitInstance);
    MH_CreateHook((void*)FindSignature("client.dll", signatures::ConstructPaintKitInstance2), hkConstructPaintKitInstance2, (void**)&ConstructPaintKitInstance2);
    MH_CreateHook((void*)FindSignature("client.dll", signatures::GetModelPath), hkGetModelPath, (void**)&GetModelPath);
    MH_CreateHook((void*)FindSignature("client.dll", signatures::Regenerateweaponskins), hkRegerateweaponskins, (void**)&Regerateweaponskins);
    MH_CreateHook((void*)FindSignature("client.dll", signatures::CreateParticleEffect), hkCreateParticleEffect, (void**)&CreateParticleEffect);
    MH_CreateHook((void*)FindSignature("client.dll", signatures::SetParticleControlPoint), hkSetParticleControlPoint, (void**)&SetParticleControlPoint);
    MH_CreateHook((void*)FindSignature("client.dll", signatures::GetParticleManager), hkGetParticleManager, (void**)&GetParticleManager);
    MH_CreateHook((void*)FindSignature("client.dll", signatures::RemoveParticle), hkRemoveParticle, (void**)&RemoveParticle);
    MH_CreateHook((void*)FindSignature("client.dll", signatures::CanViewModelRain), hkCanViewModelRain, (void**)&CanViewModelRain);
    MH_CreateHook((void*)FindSignature("soundsystem.dll", signatures::Playsound), hkPlaysound, (void**)&Playsound);
    MH_CreateHook((void*)FindSignature("scenesystem.dll", signatures::GetConvar4), hkgetconvar4, (void**)&getconvar4);
    MH_CreateHook((void*)FindSignature("scenesystem.dll", signatures::ChangeWorldSkyBox), hkChangeWorldSkyBox, (void**)&ChangeWorldSkyBox);
    MH_CreateHook((void*)FindSignature("client.dll", signatures::GetLocalPlayer), hkGetLocalPlayer, (void**)&GetLocalPlayer);
    MH_CreateHook((void*)FindSignature("client.dll", signatures::CreateDecal), hkCreateDecal, (void**)&CreateDecal);
    MH_CreateHook((void*)FindSignature("client.dll", signatures::viewmodelshadow), hkviewmodelshadow, (void**)&viewmodelshadow);
    MH_CreateHook((void*)FindSignature("vphysics2.dll", signatures::SolveTOIBodies), hkSolveTOIBodies, (void**)&SolveTOIBodies);
    MH_CreateHook((void*)FindSignature("vphysics2.dll", signatures::PhysicsSolve), hkPhysicsSolve, (void**)&PhysicsSolve);
    MH_CreateHook((void*)FindSignature("soundsystem.dll", signatures::setsndmixer), hksetsndmixer, (void**)&setsndmixer);
    MH_CreateHook((void*)FindSignature("soundsystem.dll", signatures::StopAllSounds), hkStopAllSounds, (void**)&StopAllSounds);
    MH_CreateHook((void*)FindSignature("client.dll", signatures::UpdateAnimGraph2), hkUpdateAnimGraph2, (void**)&UpdateAnimGraph2);
    MH_CreateHook((void*)FindSignature("client.dll", signatures::DrawLegs), hkLegs, (void**)&Legs);
    MH_CreateHook((void*)FindSignature("client.dll", signatures::SetAttributeName), hkSetAttributeName, (void**)&SetAttributeName);
    MH_CreateHook((void*)FindSignature("worldrenderer.dll", signatures::LoadNode), hkLoadNode, (void**)&LoadNode);
    MH_CreateHook((void*)FindSignature("client.dll", signatures::RenderStencil), hkRenderStencil, (void**)&RenderStencil);
    MH_CreateHook((void*)FindSignature("client.dll", signatures::PostDataUpdate), hkPostDataUpdate, (void**)&PostDataUpdate);
    MH_CreateHook((void*)FindSignature("engine2.dll", signatures::DemoStart), hkDemoStart, (void**)&DemoStart);
    MH_CreateHook((void*)FindSignature("engine2.dll", signatures::DemoEnd), hkDemoFileEnd, (void**)&DemoFileEnd);
    MH_CreateHook((void*)FindSignature("worldrenderer.dll", signatures::LoadLightmap), hkLoadLightmap, (void**)&LoadLightmap);
    MH_CreateHook((void*)FindSignature("client.dll", signatures::UpdateWorld), hkUpdateWorld, (void**)&UpdateWorld);
    MH_CreateHook((void*)FindSignature("resourcesystem.dll", signatures::Precache), hkPrecache, (void**)&Precache);
    MH_CreateHookApi(L"tier0.dll", "?Insert@CBufferString@@QEAAPEBDHPEBDH_N@Z", hkCBufferString_Insert, (void**)&CBufferString_Insert);
    
    MH_CreateHookApiEx(
        L"SDL3.dll", // m
        "SDL_SetWindowRelativeMouseMode",
        hkSetWindowRelativeMouseMode,
        (void**)&SetWindowRelativeMouseMode,
        nullptr);

    MH_CreateHook((void*)(uintptr_t)clientvtable[36], hkFrameStageNotify, (void**)&FrameStageNotify);
}