#pragma once
#include "pch.h"

namespace signatures
{
    // ENGINE2.DLL
    inline const char* GetConvar2 = "4C 8B 49 ? 49 8B 49 ? 4D 8D 41";
    inline const char* RenderGame = "48 89 54 24 ? 55 53 56 57 41 54 41 56 48 8D AC 24 ? ? ? ? B8";
    // RESOURCESYSTEM.DLL
    inline const char* Precache = "40 53 55 57 48 81 EC 80 00 00 00 48 8B 01 49 8B E8 48 8B FA";

    // ANIMATIONSYSTEM.DLL
    inline const char* CleanUp2 = "48 89 5C 24 ? 48 89 6C 24 ? 48 89 74 24 ? 57 41 56 41 57 48 83 EC ? 45 33 FF 48 8B D9";

    //TIER0.DLL
    inline const char* CleanUp = "4C 8D 49 ? B8 00 00 00 00";


    // CLIENT.DLL
    inline const char* Crosshair = "40 53 48 83 EC ? ? ? ? ? ? 48 8B D9 BA";
    inline const char* bob1 = "F3 0F 59 05 ? ? ? ? F3 0F 10 0E";
    inline const char* bob2 = "F3 0F 59 05 ? ? ? ? F3 0F 10 56";
    inline const char* bob3 = "F3 41 0F 59 C3 F3 0F 58 46";
    inline const char* cameragrenaderemoval = "48 85 C0 0F 84 ? ? ? ? 48 8B 0D ? ? ? ? 44 8B F6";
    inline const char* recoil1 = "E8 ? ? ? ? 49 8B 8E ? ? ? ? E8 ? ? ? ? 44 0F 28 AC 24";
    inline const char* recoil2 = "E8 ? ? ? ? 44 0F 28 AC 24 ? ? ? ? 44 0F 28 84 24";
    inline const char* sniperstencil = "EB ? 49 8B C5 4C 8D 46";
    inline const char* DrawLegs = "4C 8B DC 55 53 56 57 41 57";
    inline const char* Extrapol = "FF 90 ? ? ? ? 84 C0 0F 85 ? ? ? ? 48 8B 0D ? ? ? ? ? ? ? FF 50 ? 84 C0";
    inline const char* RenderCrosshair = "40 53 48 83 EC ? 0F 29 7C 24 ? 48 8B D9 E8";
    inline const char* RenderStencil = "45 85 C9 0F 84 ? ? ? ? 4C 8B DC";
    inline const char* MotionBlur = "48 89 5C 24 ? 57 48 83 EC ? 48 8B F9 E8 ? ? ? ? 48 3B 78";
    inline const char* SetAttributeName = "40 53 48 83 EC ? 48 8B D9 48 81 C1 ? ? ? ? E8 ? ? ? ? 48 8B CB 48 83 C4";
    inline const char* RenderPostProcess = "48 8B C4 48 89 48 ? 55 56 48 8D A8 ? ? ? ? 48 81 EC ? ? ? ? 80 BA";
    inline const char* UpdateSkyBox = "48 89 5C 24 ? 57 48 83 EC ? 48 8B F9 E8 ? ? ? ? 48 8B 47";
    inline const char* DemoEnd = "40 55 41 56 41 57 48 81 EC ? ? ? ? 48 8D 6C 24 ? 48 89 9D";
    inline const char* EmitSound = "4C 8B DC 4D 89 43 18 55 53 41 54 41 56 41 57 49";
    inline const char* DemoStart = "48 8B C4 4C 89 48 ? 55 53";
    inline const char* UpdateWorld = "48 89 5C 24 ? 55 56 57 41 54 41 55 41 56 41 57 48 8B EC 48 83 EC ? 48 8D 05 ? ? ? ? 48 C7 45";
    inline const char* PostDataUpdate = "48 8B C4 48 89 58 ? 48 89 70 ? 57 48 83 EC ? 33 F6 8B FA";
    inline const char* CreateRagdoll = "48 8B C4 53 55 56 41 55";
    inline const char* EventHandler = "40 55 53 56 57 41 56 41 57 48 8B EC 48 83 EC ? ? ? ? 4C 8B F9";
    inline const char* UpdateAnimGraph2 = "89 54 24 ? 48 89 4C 24 ? 55 57 41 54 41 55 41 57";
    inline const char* GetViewModelOffsets = "48 89 5C 24 ? 48 89 6C 24 ? 48 89 74 24 ? 57 48 83 EC ? 49 8B E8 48 8B F2 48 8B F9 E8";
    inline const char* CalcSniperSens = "48 89 6C 24 ? 48 89 74 24 ? 57 48 83 EC ? 48 8B B9 ? ? ? ? 48 8B F1";
    inline const char* CalcViewModel = "48 8B C4 55 56 57 41 57 48 8D A8 ? ? ? ? 48 81 EC ? ? ? ? 48 8B F9";
    inline const char* DrawScope = "48 8B C4 53 57 48 83 EC ? 48 8B FA";
    inline const char* OverrideView = "40 53 57 48 83 EC ? 48 8B FA E8";
    inline const char* CanDrawCrosshair = "48 89 5C 24 ? 57 48 83 EC ? 48 8B D9 E8 ? ? ? ? 48 85 C0";
    inline const char* DrawSmoke = "48 89 5C 24 ? 48 89 6C 24 ? 48 89 74 24 ? 57 41 56 41 57 48 83 EC ? 48 8B 9C 24 ? ? ? ? 4D 8B F8";
    inline const char* ProcessInput = "48 8B C4 4C 89 40 ? 48 89 48 ? 55 53 57";
    inline const char* MainLoop = "4C 89 44 24 ? 48 89 4C 24 ? 55 53 41 57";
    inline const char* SetModel = "40 53 48 83 EC ? 48 8B D9 4C 8B C2 48 8B 0D ? ? ? ? 48 8D 54 24";
    inline const char* SwitchToLeftHand = "40 53 48 83 EC ? 33 C9 E8 ? ? ? ? 48 8B D8 48 85 C0 74 ? 48 8B 00 48 8B CB FF 90 ? ? ? ? 84 C0 74 ? 48 8B 03 48 8B CB FF 90 ? ? ? ? 84 C0 74 ? 80 BB ? ? ? ? ? 74 ? 48 8B CB E8 ? ? ? ? 48 85 C0 74 ? 48 8B 10 48 8B C8 FF 92 ? ? ? ? 84 C0 74 ? C6 83 ? ? ? ? ? 48 83 C4 ? 5B C3 CC CC CC CC CC CC CC CC 40 53 48 83 EC ? 33 C9 E8 ? ? ? ? 48 8B D8 48 85 C0 74";
    inline const char* InterpolateEntities = "48 89 5C 24 ? 55 48 8D 6C 24 ? 48 81 EC ? ? ? ? 48 8B 05 ? ? ? ? 8B D9";
    inline const char* SwitchToRightHand = "40 53 48 83 EC ? 33 C9 E8 ? ? ? ? 48 8B D8 48 85 C0 74 ? 48 8B 00 48 8B CB FF 90 ? ? ? ? 84 C0 74 ? 48 8B 03 48 8B CB FF 90 ? ? ? ? 84 C0 74 ? 80 BB ? ? ? ? ? 74 ? 48 8B CB E8 ? ? ? ? 48 85 C0 74 ? 48 8B 10 48 8B C8 FF 92 ? ? ? ? 84 C0 74 ? C6 83 ? ? ? ? ? 48 83 C4 ? 5B C3 CC CC CC CC CC CC CC CC 40 53 48 83 EC ? 33 C9 E8 ? ? ? ? 48 8B D8 48 85 C0 0F 84";
    inline const char* UpdateSubClass = "4C 8B DC 53 48 81 EC ? ? ? ? 48 8B 41";
    inline const char* SetBodyGroup = "85 D2 0F 88 ? ? ? ? 55 56 57";
    inline const char* InitFilter = "44 89 4C 24 ? 4C 89 44 24 ? 48 89 54 24 ? 48 89 4C 24 ? 55";
    inline const char* BuildFlagBitmask = "45 85 C0 7E ? 41 BA";
    inline const char* ConstructPaintKitInstance2 = "48 89 5C 24 ? 56 48 83 EC ? 48 8B 01 FF 50";
    inline const char* ConstructPaintKitInstance = "89 54 24 ? 53 48 83 EC ? 48 8B D9 48 8D 54 24 ? 48 81 C1 ? ? ? ? 4C 8B C1 E8 ? ? ? ? 4C 63 C0 44 3B 83 ? ? ? ? 73 ? 41 83 F8 ? 74 ? 33 D2 F7 83 ? ? ? ? ? ? ? ? 44 8B CA 74 ? 4C 8B 8B ? ? ? ? 49 8B C0 49 8B C8 48 C1 E0 ? ? ? ? ? 74 ? F7 83 ? ? ? ? ? ? ? ? 74 ? 48 8B 93 ? ? ? ? 48 C1 E1 ? 48 8B 44 11 ? 48 83 C4 ? 5B C3 33 C0 48 83 C4 ? 5B C3 ? ? ? ? ? ? ? ? ? ? ? ? 48 89 5C 24 ? 55";
    inline const char* GetConvar = "40 55 53 56 57 41 56 48 8B EC 48 83 EC ? 45 8B F0 8B DA 48 8B F9 E8 ? ? ? ? 48 8B F0 48 85 C0 0F 84 ? ? ? ? 44 89 75 ? 4C 8B 77 ? 4C 89 A4 24 ? ? ? ? 45 33 E4 4C 89 BC 24 ? ? ? ? 41 0F B7 4E ? E8 ? ? ? ? 48 8B 4F ? 4C 8B F8 44 8B 41 ? 49 C1 E8 ? 41 F6 C0 ? 74 ? 8B 4D ? 4D 8B 46 ? 49 8B 56 ? 89 4D ? 48 8D 4D ? FF 50 ? 4C 8B C6 48 8D 55 ? 48 8B CF E8 ? ? ? ? 84 C0 0F 85 ? ? ? ? 4C 8D 4D ? 45 8B C4 8B D3 48 8B CF E8 ? ? ? ? E9 ? ? ? ? 4C 8B CE 4C 89 64 24 ? 4C 8D 45 ? 8B D3 48 8B CF E8 ? ? ? ? 84 C0 0F 84 ? ? ? ? 8B 06 48 8B CE 89 45 ? 8B 45 ? 89 06 4D 8B 46 ? 49 8B 56 ? 41 FF 57 ? 4C 8B C6 48 8D 55 ? 48 8B CF E8 ? ? ? ? 84 C0 0F 85 ? ? ? ? 48 8D 55 ? C7 45 ? ? ? ? ? 48 8D 4D ? 44 89 65 ? 4C 89 65 ? 41 FF 57 ? 4C 8D 45 ? C7 45 ? ? ? ? ? 48 8B D6 44 89 65 ? 48 8B CF 4C 89 65 ? E8 ? ? ? ? 41 FF 46 ? 48 8D 05 ? ? ? ? 8B 4D ? 0F BA E1 ? 73 ? 48 8D 4D ? EB ? F7 C1 ? ? ? ? 48 8B C8 48 0F 47 4D ? 8B 55 ? 0F BA E2 ? 73 ? 48 8D 45 ? EB ? F7 C2 ? ? ? ? 48 0F 47 45 ? 4C 89 64 24 ? 4C 8D 4D ? 48 89 4C 24 ? 4C 8B C6 48 8B CF 48 89 44 24 ? 8B D3 E8 ? ? ? ? 33 D2 48 8D 4D ? FF 15 ? ? ? ? 33 D2 48 8D 4D ? FF 15 ? ? ? ? 4C 8B A4 24 ? ? ? ? 4C 8B BC 24 ? ? ? ? 48 83 C4 ? 41 5E 5F 5E 5B 5D C3 CC 40 55 53 56 57 41 56";
    inline const char* RemoveParticle = "83 FA ?? 0F 84 ?? ?? ?? ?? 41 54";
    inline const char* BuildModern = "48 85 C9 0F 84 ? ? ? ? 48 8B C4 48 89 50";
    inline const char* Regenerateweaponskins = "48 83 EC ? E8 ? ? ? ? 48 85 C0 0F 84 ? ? ? ? 48 8B 10";
    inline const char* SetParticleControlPoint = "48 89 5C 24 ?? 48 89 74 24 ?? 57 48 83 EC ?? F3 0F 10 1D ?? ?? ?? ?? 41 8B F8 8B DA 4C 8D 05";
    inline const char* CreateParticleEffect = "4C 8B DC 53 48 81 EC ?? ?? ?? ?? F2 0F 10 05";
    inline const char* GetParticleManager = "48 8B 05 ? ? ? ? C3 ? ? ? ? ? ? ? ? 48 89 5C 24 ? 57 B8";
    inline const char* GetModelPath = "48 89 5C 24 ? 57 48 83 EC ? 48 8B 41 ? 48 8B DA 33 FF ? ? ? 48 85 D2 74 ? 48 8B 40 ? 4C 63 05 ? ? ? ? 48 8B 88 ? ? ? ? ? ? ? ? ? B9 ? ? ? ? 66 3B C1 74 ? ? ? ? ? EB ? 48 8B CF 48 85 C9 74 ? 48 8B 49 ? ? ? ? FF 50 ? 48 85 C0 74 ? ? ? ? 48 8B B8";
    inline const char* CanViewModelRain = "40 53 48 83 EC ? 48 8B D9 E8 ? ? ? ? 48 8B 8B ? ? ? ? E8";
    inline const char* TraceShape = "48 89 54 24 ? 48 89 4C 24 ? 55 53 56 57 41 54 41 56 41 57 48 8D AC 24 ? ? ? ? B8";
    inline const char* GrenadeView = "48 8B C4 55 53 56 41 56 48 8D A8 ? ? ? ? 48 81 EC ? ? ? ? 44 0F 29 48";
    inline const char* CameraGrenade1 = "40 53 48 83 EC ? 48 8B D9 E8 ? ? ? ? 48 85 C0 0F 84 ? ? ? ? 80 BB ? ? ? ? 00 48 89 7C 24";
    inline const char* CreateDecal = "48 8B C4 48 89 58 ? 48 89 48 ? 55 56 57 41 54 41 55 41 56 41 57 48 8D A8 ? ? ? ? 48 81 EC ? ? ? ? 0F 29 70 ? 4C 8D 45";
    inline const char* GetItemLoadout = "40 55 48 83 EC ? 49 63 E8";
    inline const char* viewmodelshadow = "4C 89 44 24 ? 48 89 54 24 ? 48 89 4C 24 ? 55 41 55";
    inline const char* Traj = "48 8B C4 48 89 50 ? 55 53 56 57 48 8D 68";
    inline const char* TrajLine = "48 89 5C 24 ? 57 48 83 EC ? 83 B9 ? ? ? ? 00 48 8B FA 48 8B D9 75";
    // PARTICLES.DLL
    inline const char* InitParticles = "44 89 44 24 ? 89 54 24 ? 55 53";

    // SOUNDSYSTEM.DLL
    inline const char* Playsound = "48 89 5C 24 ? 48 89 74 24 ? 48 89 7C 24 ? 55 48 8D 6C 24 ? 48 81 EC ? ? ? ? 33 F6 C7 45 ? ? ? ? ? 4C 8B C1";
    inline const char* GetSfx = "48 8B C4 44 88 48";
    inline const char* GetConvar3 = "4C 8B 49 ? 49 8B 49 ? 4D 8D 41";
    inline const char* setsndmixer = "48 85 C9 0F 84 ? ? ? ? 56 57";
    inline const char* StopAllSounds = "41 56 48 83 EC ? 48 89 5C 24 ? 48 89 7C 24";
    inline const char* GetBase = "48 8D 05 ? ? ? ? 48 8B D7 4C 03 C8";
    inline const char* GetIndex = "48 63 05 ? ? ? ? C6 05";
    // WORLDRENDERER.DLL
    // inline const char* LoadNode = "4D 85 C9 0F 84 ? ? ? ? 48 8B C4";
    inline const char* SceneNode = "4D 85 C0 0F 84 ? ? ? ? 53";
    inline const char* LoadLightmap = "44 88 44 24 ? 48 89 4C 24";
    // VPHYSICS2.DLL
    inline const char* PhysicsSolve = "4C 89 4C 24 ? 55 53 57 41 54";
    inline const char* SolveTOIBodies = "48 8B C4 48 89 50 ? 48 89 48 ? 55 53 56 41 55";
    inline const char* PhysicsCollide = "4C 8B DC 49 89 5B ? 55 56 57 41 56";
    ;
    inline const char* FinalizeHierarchyUpdate = "48 89 5C 24 ? 55 56 57 41 54 41 55 41 56 41 57 48 8D 6C 24 ? 48 81 EC ? ? ? ? 83 BA ? ? ? ? 00";

    // RENDERSYSTEMDX11.DLL
    inline const char* LoadTexture = "48 89 5C 24 ? 4C 89 4C 24 ? 48 89 4C 24";
    inline const char* create_ps = "48 8B C4 55 56 48 8D 6C 24 88 48 81 EC 78 01 00 00 48 89 78 E8 45 32 DB 4C 89 60 E0 4C 8B E2 4C 89 68 D8 4C 8B E9 4C 89 70 D0 45 33 F6 4C 89 78 C8 8B 05 ?? ?? ?? ?? 49 63 F0 44 89 74 24 30 44 88 5C 24 34 83 F8 05";

    // MATERIALSYSTEM2.DLL
    inline const char* RenderQuad = "4C 89 4C 24 ? 4C 89 44 24 ? 48 89 54 24 ? 55 41 55";
    inline const char* RenderConvexGeometry = "4C 89 4C 24 ? 4C 89 44 24 ? 48 89 54 24 ? 55 41 57";
    // TIER0.DLL
    inline const char* FindConVar = "40 53 55 56 41 56 41 57 48 83 EC ? 49 8B D8 48 8D B1 ? ? ? ? 4C 8B F2 48 8B E9 FF 15 ? ? ? ? 8B D0 39 46 ? 75 ? 66 FF 46 ? EB ? ? ? 90 85 C0 75 ? B9 ? ? ? ? ? ? ? ? 75 ? 66 C7 46 ? ? ? 89 56 ? EB ? 48 8B CE E8 ? ? ? ? 41 BF ? ? ? ? 48 89 7C 24 ? 4C 89 6C 24 ? 66 41 3B DF 74 ? 41 BD ? ? ? ? 66 44 85 6D";
    // SCENESYSTEM.DLL
    inline const char* GetSkyBoxFog = "48 8B C4 48 89 58 ? 55 56 57 41 56 41 57 48 8D 68 ? 48 81 EC ? ? ? ? 4C 8B 75";
    inline const char* GetFog = "48 85 C9 0F 84 ? ? ? ? 48 89 5C 24 ? 48 89 74 24";
    inline const char* GetConvar4 = "4C 8B 49 ? 49 8B 49";
    inline const char* GetConvar5 = "4C 8B DC 53 48 81 EC ? ? ? ? 0F 57 C0";
    inline const char* ChangeWorldSkyBox = "48 89 5C 24 ?? 57 48 83 EC ?? 48 8B 0D ?? ?? ?? ?? 48 8B DA";
    inline const char* DrawObject = "48 8B C4 53 57 41 54";
    inline const char* GenerativePrimitives = "48 8B C4 48 89 58 ? 48 89 50 ? 55 56 57 41 54 41 55 41 56 41 57 48 8D A8 ? ? ? ? 48 81 EC ? ? ? ? 0F 29 70 ? 45 33 F6";
}