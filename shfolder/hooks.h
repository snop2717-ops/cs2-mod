#pragma once
#include "pch.h"
#include <iostream>

inline bool ChangedRain = false;
inline bool ChangedGloves = false;
inline bool Demo = false;
void ApplyStickers(uintptr_t& econ);

namespace hooks
{
    inline SafetyHookInline GetViewModelOffsetHook;
    inline SafetyHookInline CalcSniperSensHook;
    inline SafetyHookInline CalcViewModelHook;
    inline SafetyHookInline DrawScopeHook;
    inline SafetyHookInline OverrideViewHook;
    inline SafetyHookInline CanDrawCrosshairHook;
    inline SafetyHookInline InitParticlesHook;
    inline SafetyHookInline ProcessInputHook;
    inline SafetyHookInline SetModelHook;
    inline SafetyHookInline UpdateSubClassHook;
    inline SafetyHookInline SetBodyGroupHook;

    inline SafetyHookInline ConstructPaintKitInstanceHook;
    inline SafetyHookInline ConstructPaintKitInstance2Hook;
    inline SafetyHookInline GetModelPathHook;
    inline SafetyHookInline RegerateweaponskinsHook;
    inline SafetyHookInline CreateParticleEffectHook;
    inline SafetyHookInline SetParticleControlPointHook;
    inline SafetyHookInline GetParticleManagerHook;
    inline SafetyHookInline RemoveParticleHook;
    inline SafetyHookInline CanViewModelRainHook;
    inline SafetyHookInline PlaysoundHook;
    inline SafetyHookInline GetConvar4Hook;
    inline SafetyHookInline GetLocalPlayerHook;
    inline SafetyHookInline CreateDecalHook;
    inline SafetyHookInline PhysicsSolveHook;
    inline SafetyHookInline setsndmixerHook;
    inline SafetyHookInline StopAllSoundsHook;
    inline SafetyHookInline UpdateAnimGraph2Hook;
    inline SafetyHookInline LegsHook;
    inline SafetyHookInline SetAttributeNameHook;
    inline SafetyHookInline SceneNodesHook;
    inline SafetyHookInline PostDataUpdateHook;
    inline SafetyHookInline DemoStartHook;
    inline SafetyHookInline DemoFileEndHook;
    inline SafetyHookInline LoadLightmapHook;
    inline SafetyHookInline UpdateWorldHook;
    inline SafetyHookInline PrecacheHook;
    inline SafetyHookInline CBufferString_InsertHook;
    inline SafetyHookInline SetWindowRelativeMouseModeHook;
    inline SafetyHookInline FrameStageNotifyHook;

    inline bool Scoped = false;
    inline float Currentfov = 0;
    void load();

    inline bool(__fastcall* CalcViewModel)(__int64 a1, Vector* position, Vector* rotation);
    bool __fastcall hkCalcViewModel(__int64 a1, Vector* position, Vector* rotation);

    inline void(__fastcall* GetViewModelOffset)(__int64 a1, Vector* viewmodelOffsets, float* viewmodelFov);
    void __fastcall hkGetViewModelOffset(__int64 a1, Vector* viewmodelOffsets, float* viewmodelFov);

    inline void(__fastcall* CalcSniperSens)(__int64 a1);
    void __fastcall hkCalcSniperSens(__int64 a1);

    inline __int64(__fastcall* DrawScope)(__int64 a1, void* a2);
    __int64 __fastcall hkDrawScope(__int64 a1, void* a2);

    inline __int64(__fastcall* Precache)(__int64* a1, __int64 a2, const char* a3);
    inline __int64 __fastcall hkPrecache(__int64* a1, __int64 a2, const char* a3)
    {
        return Precache(a1, a2, a3);
    }

    inline __int64*(__fastcall* CBufferString_Insert)(__int64* self, int a2, const char* a3, int a4, bool a5);
    inline __int64* __fastcall hkCBufferString_Insert(__int64* self, int a2, const char* a3, int a4, bool a5)
    {
        return CBufferString_Insert(self, a2, a3, a4, a5);
    }

        inline __int64(__fastcall* DemoStart)(__int64 a1, const char* a2, char a3, void* a4);
    inline __int64 __fastcall hkDemoStart(__int64 a1, const char* a2, char a3, void* a4)
    {
        Demo = true;
        return DemoStart(a1, a2, a3, a4);
    }

    inline __int64(__fastcall* DemoFileEnd)(__int64 a1, __int64 a2, __int64 a3);

    inline __int64 __fastcall hkDemoFileEnd(__int64 a1, __int64 a2, __int64 a3)
    {
        Demo = false;
        return DemoFileEnd(a1, a2, a3);
    }
    inline __int64(__fastcall* CreateParticleEffect)(
        __int64 a1,
        unsigned int* a2,
        const char* a3,
        int a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        int a8);

    __int64 __fastcall hkCreateParticleEffect(
        __int64 a1,
        unsigned int* a2,
        const char* a3,
        int a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        int a8);


    inline __int64(__fastcall* LoadLightmap)(void* a1, __int64 a2, char a3);
    inline __int64 __fastcall hkLoadLightmap(void* a1, __int64 a2, char a3)
    {
        return config::graphics::enableplayershadows2 ? LoadLightmap(a1, a2, a3) : 0;
    }

    inline void(__fastcall* RenderStencil)(double a1, __int64 a2, __int64 a3, int a4);
    inline void __fastcall hkRenderStencil(double a1, __int64 a2, __int64 a3, int a4)
    {
        if (config::graphics::enablehair)
            RenderStencil(a1, a2, a3, a4);
    }
    inline void(__fastcall* SceneNodes)(int** a1, __int64 a2, __int64 a3);
    void __fastcall hkSceneNodes(int** a1, __int64 a2, __int64 a3);

    inline __int64(__fastcall* UpdateWorld)(__int64 a1, __int64 a2);
    inline __int64 __fastcall hkUpdateWorld(__int64 a1, __int64 a2)
    {
        bool isRoundStart = IsRoundStart();
        if (isRoundStart)
            return UpdateWorld(a1, a2);

        return config::gameplay::updateworld ? UpdateWorld(a1, a2) : 0;
    }
    inline __int64(__fastcall* RenderPostProcess)(__int64 a1, __m128 *a2, char a3, __int64 a4, __int64 a5, __int64 a6, char a7);
    inline __int64 __fastcall hkRenderPostProcess(__int64 a1, __m128 *a2, char a3, __int64 a4, __int64 a5, __int64 a6, char a7)
    {
        if (!config::graphics::enablepostprocessing)
            return 0;
        return config::graphics::enablepostprocessing ? RenderPostProcess(a1, a2, a3, a4, a5, a6, a7) : 0;
    }

        inline void(__fastcall* PostDataUpdate)(__int64 a1, unsigned int a2);

        inline void __fastcall hkPostDataUpdate(__int64 a1, unsigned int a2)
        {
            PostDataUpdate(a1, a2);
        }

    inline __int64(__fastcall* UpdateAnimGraph2)(__int64 a1, unsigned int a2);
    inline __int64 __fastcall hkUpdateAnimGraph2(__int64 a1, unsigned int a2)
    {
        return config::graphics::enableanimgraph2 ? UpdateAnimGraph2(a1, a2) : 0;
    }
    inline __int64(__fastcall* BarnApiEnable)(__int64 a1, __int64 a2, __int64 a3, __int64 a4, __int64 a5);
    inline __int64 __fastcall hkBarnApiEnable(__int64 a1, __int64 a2, __int64 a3, __int64 a4, __int64 a5)
    {
        return config::graphics::enableplayershadows ? BarnApiEnable(a1, a2, a3, a4, a5) : 0;
    }

    inline __int64 (*GetParticleManager)();
    inline __int64 hkGetParticleManager()
    {
        return GetParticleManager();
    }

    inline __int64 (*GetLocalPlayer)();
    inline __int64 hkGetLocalPlayer()
    {
        return GetLocalPlayer();
    }
    inline void(__fastcall* Playsound)(const char* a1);
    inline void __fastcall hkPlaysound(const char* a1)
    {
        return Playsound(a1);
    }

    inline __int64(__fastcall* SetParticleControlPoint)(__int64 a1, unsigned int a2, int a3, __int64 a4, int a5);
    inline __int64 __fastcall hkSetParticleControlPoint(__int64 a1, unsigned int a2, int a3, __int64 a4, int a5)
    {
        return SetParticleControlPoint(a1, a2, a3, a4, a5);
    }

    inline void(__fastcall* OverrideView)(__int64 a1, __int64 a2);
    void __fastcall hkOverrideView(__int64 a1, __int64 a2);

    inline void(__fastcall* LoadNode)(__int64** a1, __int64 a2, int a3, __int64 a4);
    void __fastcall hkLoadNode(__int64** a1, __int64 a2, int a3, __int64 a4);

    inline bool(__fastcall* CanDrawCrosshair)(__int64 a1);
    bool __fastcall hkCanDrawCrosshair(__int64 a1);

    inline __int64(__fastcall* InitParticles)(__int64 a1, unsigned int a2, unsigned int a3, __int64 a4, int a5, char a6);
    __int64 __fastcall hkInitParticles(__int64 a1, unsigned int a2, unsigned int a3, __int64 a4, int a5, char a6);

    inline void(__fastcall* RemoveParticle)(__int64 a1, __int64 a2, unsigned __int8 a3, char a4);
    inline void __fastcall hkRemoveParticle(__int64 a1, __int64 a2, unsigned __int8 a3, char a4)
    {
        return RemoveParticle(a1, a2, a3, a4);
    }

    inline void(__fastcall* SetBodyGroup)(__int64 a1, int a2, int a3);
    inline void __fastcall hkSetBodyGroup(__int64 a1, int a2, int a3)
    {
        return SetBodyGroup(a1, a2, a3);
    }

    inline __int64(__fastcall* SetModel)(__int64 a1, const char* a2);
    inline __int64 __fastcall hkSetModel(__int64 a1, const char* a2)
    {
        return SetModel(a1, a2);
    }
    inline void(* StopAllSounds)();
    inline void hkStopAllSounds()
    {
        StopAllSounds();
    }

    inline __int64(__fastcall* UpdateSkyBox)(__int64 a1);
    inline __int64 __fastcall hkUpdateSkyBox(__int64 a1)
    {
        return UpdateSkyBox(a1);
    }

        inline void(__fastcall* UpdatePostProcess)(__int64 a1, void* a2);
    inline void __fastcall hkUpdatePostProcess(__int64 a1, void* a2)
    {
        if (config::graphics::enablepostprocessing)
            return;

        UpdatePostProcess(a1, a2);
    }
    inline void(__fastcall* Legs)(__int64 *a1, __int64 *a2, __int64 a3, __int64 a4, __int64 a5);
    inline void __fastcall hkLegs(__int64 *a1, __int64 *a2, __int64 a3, __int64 a4, __int64 a5)
    {
        if (config::graphics::removelocalplayerlegs)
            return ;

        Legs(a1, a2, a3, a4, a5);
    }

    inline char(__fastcall* CanViewModelRain)(__int64 a1);
    char __fastcall hkCanViewModelRain(__int64 a1);

    inline void(* SetAttributeName)(__int64 a1, const char* a2, float a3);
    inline void hkSetAttributeName(__int64 a1, const char* a2, float a3)
    {
        if (strstr(a2, "sticker slot") && config::gameplay::stickers)
            return;

        SetAttributeName(a1, a2, a3);
    }

    inline void(__fastcall* UpdateSubClass)(uintptr_t a1);
    void __fastcall hkUpdateSubClass(uintptr_t a1);

    inline __int64(__fastcall* getconvar)(__int64 a1, int a2);
    __int64 __fastcall hkgetconvar(__int64 a1, int a2);

    inline __int64(__fastcall* getconvar2)(__int64 a1, int a2);
    __int64 __fastcall hkgetconvar2(__int64 a1, int a2);

    inline __int64(__fastcall* getconvar3)(__int64 a1, int a2);
    __int64 __fastcall hkgetconvar3(__int64 a1, int a2);

    inline __int64(__fastcall* getconvar4)(__int64 a1, int a2);
    __int64 __fastcall hkgetconvar4(__int64 a1, int a2);

    inline unsigned __int64(__fastcall* SolveTOIBodies)(__int64 a1, __int64 a2, __int64 a3);
    unsigned __int64 __fastcall hkSolveTOIBodies(__int64 a1, __int64 a2, __int64 a3);

    inline __int64(__fastcall* PhysicsSolve)(__int64 a1, __int64 a2, char a3, __int64 a4);
    __int64 __fastcall hkPhysicsSolve(__int64 a1, __int64 a2, char a3, __int64 a4);

    inline void(__fastcall* setsndmixer)(const char* a1, const char* a2, float a3, __int64 a4);
    inline void __fastcall hksetsndmixer(const char* a1, const char* a2, float a3, __int64 a4)
    {
        return setsndmixer(a1, a2, a3, a4);
    }

    inline __int64(__fastcall* CreateDecal)(__int64 a1, __int64 a2);
    inline __int64 __fastcall hkCreateDecal(__int64 a1, __int64 a2)
    {
        return config::graphics::enabledecals ? CreateDecal(a1, a2) : 0;
    }

    inline CPaintKit*(__fastcall* ConstructPaintKitInstance)(__int64 a1, int a2);
    CPaintKit* __fastcall hkConstructPaintKitInstance(__int64 a1, int a2);

    inline CPaintKit*(__fastcall* ConstructPaintKitInstance2)(__int64 a1);
    CPaintKit* __fastcall hkConstructPaintKitInstance2(__int64 a1);

    inline void(__fastcall* FrameStageNotify)(void* thisptr, int stage);
    void __fastcall hkFrameStageNotify(void* thisptr, int stage);

    inline bool(__fastcall* ProcessInput)(CCSGOInput* pInput, int nSlot, CUserCmd* pCmd);
    bool __fastcall hkProcessInput(CCSGOInput* pInput, int nSlot, CUserCmd* pCmd);

    inline void* lastsdk3ptr = 0;
    inline bool lastsdk3bool = 0;
    inline __int64(__fastcall* SetWindowRelativeMouseMode)(void* thisPtr, bool enabled);
    inline __int64 __fastcall hkSetWindowRelativeMouseMode(void* thisPtr, bool enabled)
    {
        lastsdk3bool = enabled;
        lastsdk3ptr = thisPtr;

        return SetWindowRelativeMouseMode(thisPtr, enabled);
    }

    inline __int64(__fastcall* viewmodelshadow)(int* a1, int* a2, __int64 a3);
    inline __int64 __fastcall hkviewmodelshadow(int* a1, int* a2, __int64 a3)
    {
        return config::graphics::enableplayershadows ? viewmodelshadow(a1, a2, a3) : 0;
    }
    inline const char**(__fastcall* GetModelPath)(__int64 a1, const char** a2);
    const char** __fastcall hkGetModelPath(__int64 a1, const char** a2);

    inline __int64 (*Regerateweaponskins)();
    inline __int64 hkRegerateweaponskins()
    {
        return Regerateweaponskins();
    }
}