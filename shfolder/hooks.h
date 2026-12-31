#pragma once
#include "pch.h"
#include <iostream>
#include <string>
#include <iomanip>

inline bool ChangedRain = false;
inline bool ChangedGloves = false;
inline bool Demo = false;
void ApplyStickers(uintptr_t& econ);

class shader_object
{
  public:
    std::byte pad_00[0x38];
    char name; // 0x38
    std::byte pad_39[0x10F];
    ID3D11PixelShader* object; // 0x148
};

namespace hooks
{
    inline bool Scoped = false;
    inline float Currentfov = 0;
    void load();

    inline bool(__fastcall* CalcViewModel)(__int64 a1, Vector* position, Vector* rotation);
    bool __fastcall hkCalcViewModel(__int64 a1, Vector* position, Vector* rotation);

    inline void(__fastcall* GetViewModelOffset)(__int64 a1, Vector* viewmodelOffsets,
                                                float* viewmodelFov);
    
    void __fastcall hkGetViewModelOffset(__int64 a1, Vector* viewmodelOffsets,
                                         float* viewmodelFov);

    inline void(__fastcall* CalcSniperSens)(__int64 a1);
    void __fastcall hkCalcSniperSens(__int64 a1);

    inline __int64(__fastcall* DrawScope)(__int64 a1, void* a2);
    __int64 __fastcall hkDrawScope(__int64 a1, void* a2);

    inline uint64_t(__fastcall* ThreadNanoSleep)(uint32_t ns);
    inline uint64_t __fastcall hkThreadNanoSleep(uint32_t ns)
    {
        if (config::gameplay::fpx_max_fix)
        {
            thread_local HANDLE timer = CreateWaitableTimerExW(0, 0, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
            if (ns < 1'000'000 || !timer)
                return ThreadNanoSleep(ns);

            LARGE_INTEGER f, t0, t1, due{ .QuadPart = -int64_t(ns - 500'000) / 100 };
            QueryPerformanceCounter(&t0);
            SetWaitableTimer(timer, &due, 0, 0, 0, 0);
            WaitForSingleObject(timer, INFINITE);
            QueryPerformanceCounter(&t1);
            QueryPerformanceFrequency(&f);

            uint64_t slept = (t1.QuadPart - t0.QuadPart) * 1'000'000'000 / f.QuadPart;

            return slept < ns ? slept + ThreadNanoSleep(ns - slept) : slept;
        }

        return ThreadNanoSleep(ns);
    }
    inline double(__fastcall* Crosshair)(__int64 a1);
    inline double Crosshairhook(__int64 a1)
    {
        double result = Crosshair(a1);
        *(float*)(a1 + 28) = 400;
        return result;
    }
    inline char(__fastcall* RenderCrosshair)(float* a1);
    inline char __fastcall hkRenderCrosshair(float* a1)
    {
        char result = RenderCrosshair(a1); // let scaling happen first
        if (config::gameplay::crosshair_length != -1)
            a1[7] = config::gameplay::crosshair_length; // test value for length
        return result;    
    }

    inline __int64(__fastcall* RenderGame)(unsigned __int64 a1, unsigned __int64 a2);
    inline __int64 __fastcall hkRenderGame(unsigned __int64 a1, unsigned __int64 a2)
    {
        static bool init = false;
        if (!init)
        {
            DumpAllSchemaOffsets((CSchemaSystem*)cs2_sdk::offsets::interfaces::g_schema);
            runtime_cs2_dumper::init();
            init = true; 
        }
        float old1 = *(float*)(convars::fog_density + 88);
        float old2 = *(float*)(convars::fog_start + 88);
        float old3 = *(float*)(convars::fog_end + 88);
        float old4 = *(float*)(convars::fog_exponent + 88);
        bool old5 = *(bool*)(convars::fog_override_enable + 88);
        bool old6 = *(bool*)(convars::direct_light + 88);
        bool old7 = *(bool*)(convars::indirect_light + 88);
        bool old8 = *(bool*)(convars::postprocess_enable + 88);
        *(float*)(convars::fog_density + 88) = config::graphics::fog_density;
        *(float*)(convars::fog_start + 88) = config::graphics::fog_start;
        *(float*)(convars::fog_end + 88) = config::graphics::fog_end;
        *(float*)(convars::fog_exponent + 88) = 1;
        *(bool*)(convars::fog_override_enable + 88) = config::graphics::fog_enable;
        *(bool*)(convars::direct_light + 88) = config::graphics::enableplayershadows;
        *(bool*)(convars::indirect_light + 88) = config::graphics::enableindirectlighting;
        *(bool*)(convars::postprocess_enable + 88) = config::graphics::enablepostprocessing;

        __int64 result = RenderGame(a1, a2);

        *(float*)(convars::fog_density + 88) = old1;
        *(float*)(convars::fog_start + 88) = old2;
        *(float*)(convars::fog_end + 88) = old3;
        *(float*)(convars::fog_exponent + 88) = old4;
        *(bool*)(convars::fog_override_enable + 88) = old5;
        *(bool*)(convars::direct_light + 88) = old6;
        *(bool*)(convars::indirect_light + 88) = old7;
        *(bool*)(convars::postprocess_enable + 88) = old8;

        return result;
    }

    inline uint32_t(__fastcall* create_ps)(shader_object* shader, const uint8_t* code, int32_t size);
    static uint32_t hk_create_ps(shader_object* shader, const uint8_t* code, int32_t size);

    inline __int64(__fastcall* GetSkyBoxFog)(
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
        unsigned __int8* a11);

    inline __int64 __fastcall hkGetSkyBoxFog(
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
        unsigned __int8* a11)
    {
        *(__m128*)(convars::fog_hdr + 88) = _mm_set1_ps(1.0f);
        *(bool*)(convars::fog_override + 88) = true;
        *(Vector*)(convars::fog_color + 88) = { config::graphics::fog_color.x, config::graphics::fog_color.y, config::graphics::fog_color.z };

        __int64 result = GetSkyBoxFog(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11);

        *(__m128*)(convars::fog_hdr + 88) = _mm_set1_ps(-1.0f);
        *(bool*)(convars::fog_override + 88) = false;
        *(Vector*)(convars::fog_color + 88) = { -1, -1, -1 };

        return result;
    }

    inline __int64(__fastcall* GetFog)(float* a1, __m128* a2, bool a3, bool a4, float* a5);
    inline __int64 __fastcall hkGetFog(float* a1, __m128* a2, bool a3, bool a4, float* a5)
    {
        bool old_override = *(bool*)(convars::fog_hdr + 88);
        Vector old_color = *(Vector*)(convars::fog_color + 88);
        __m128 old_hdr2 = *(__m128*)(convars::fog_hdr + 88);

        *(__m128*)(convars::fog_hdr + 88) = _mm_set1_ps(1.0f);
        *(bool*)(convars::fog_override + 88) = true;
        *(Vector*)(convars::fog_color + 88) = { config::graphics::fog_color.x, config::graphics::fog_color.y, config::graphics::fog_color.z };

        __int64 result = GetFog(a1, a2, a3, a4, a5);

        *(__m128*)(convars::fog_hdr + 88) = _mm_set1_ps(-1.0f);
        *(bool*)(convars::fog_override + 88) = false;
        *(Vector*)(convars::fog_color + 88) = { -1, -1, -1 };

        return result;
    }
    inline __int64*(__fastcall* CBufferString_Insert)(__int64* self, int a2, const char* a3, int a4, bool a5);
    inline __int64* __fastcall hkCBufferString_Insert(__int64* self, int a2, const char* a3, int a4, bool a5)
    {
        return CBufferString_Insert(self, a2, a3, a4, a5);
    }

    inline __int64*(__fastcall* CBufferString_SetExtension)(__int64* self, const char* a2, bool a3);
    inline __int64* __fastcall hkCBufferString_SetExtension(__int64* self, const char* a2, bool a3)
    {
        return CBufferString_SetExtension(self, a2, a3);
    }

    inline void(__fastcall* CBufferString_Purge)(__int64* self, int a2);
    inline void __fastcall hkCBufferString_Purge(__int64* self, int a2)
    {
        CBufferString_Purge(self, a2);
    }

    inline __int64(__fastcall* DemoStart)(__int64 a1, const char* a2, char a3, void* a4);
    inline __int64 __fastcall hkDemoStart(__int64 a1, const char* a2, char a3, void* a4)
    {
        Demo = true;
        return DemoStart(a1, a2, a3, a4);
    }
    inline __int64(__fastcall* SwitchToLeftHand)();
    inline __int64 __fastcall hkSwitchToLeftHand()
    {
        return SwitchToLeftHand();
    }
    inline __int64(__fastcall* SwitchToRightHand)();
    inline __int64 __fastcall hkSwitchToRightHand()
    {
        return SwitchToLeftHand();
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

    inline __int64& (*GetParticleManager)();
    inline __int64& hkGetParticleManager()
    {
        return GetParticleManager();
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
    inline void (*StopAllSounds)();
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
    inline void(__fastcall* Legs)(__int64* a1, __int64* a2, __int64 a3, __int64 a4, __int64 a5);
    inline void __fastcall hkLegs(__int64* a1, __int64* a2, __int64 a3, __int64 a4, __int64 a5)
    {
        if (config::graphics::removelocalplayerlegs)
            return;

        Legs(a1, a2, a3, a4, a5);
    }

    inline char(__fastcall* CanViewModelRain)(__int64 a1);
    char __fastcall hkCanViewModelRain(__int64 a1);

    inline void (*SetAttributeName)(__int64 a1, const char* a2, float a3);
    inline void hkSetAttributeName(__int64 a1, const char* a2, float a3)
    {
        if (strstr(a2, "sticker slot") && config::gameplay::stickers)
            return;

        SetAttributeName(a1, a2, a3);
    }

    inline void(__fastcall* UpdateSubClass)(uintptr_t a1);
    void __fastcall hkUpdateSubClass(uintptr_t a1);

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
    inline __int64(__fastcall* CleanUp)(void* a1);
    inline __int64 __fastcall hkCleanUp(void* a1)
    {
        __try
        {
            return CleanUp(a1);
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
        }

        return 0;
    }

        inline void(__fastcall* CleanUp2)(__int64** a1);
    inline void __fastcall hkCleanUp2(__int64** a1)
    {
        __try
        {
            CleanUp2(a1);
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
        }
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

    inline void (__fastcall* InterpolateEntities)(unsigned int a1, float a2);
    inline void __fastcall hkInterpolateEntities(unsigned int a1, float a2)
    {
        *(bool*)(convars::extrapolation + 88) = config::gameplay::extrapolation;
         InterpolateEntities(a1, a2);
        *(bool*)(convars::extrapolation + 88) = true;
    }


    inline void* (__fastcall* GetSfx)(__int64 a1, const char* a2, __int64 a3, unsigned __int8 a4);

    inline void* __fastcall hkGetSfx(__int64 a1, const char* a2, __int64 a3, unsigned __int8 a4)
    {

    return GetSfx(
            a1,
            config::sound::old_csgo_sounds ? sound_swap::replacement(a2) : a2,
            a3,
            a4);
    }

    inline std::vector<Vector> trajs;

    inline __int64(__fastcall* TrajLine)(__int64 a1, unsigned __int64* a2);
    inline __int64 __fastcall hkTrajLine(__int64 a1, unsigned __int64* a2)
    {
        if (a2)
            trajs.push_back(*reinterpret_cast<const Vector*>(a2)); // copies all 12 bytesc

        return 0;
    }
    inline void(__fastcall* Traj)(__int64 a1, __int64 a2, __int64 a3);
    inline void __fastcall hkTraj(__int64 a1, __int64 a2, __int64 a3)
    {
        trajs.clear();
        Traj(a1, a2, a3);
    }

    inline void (__fastcall* CameraGrenade1)(__int64 a1);
    inline void __fastcall hkCameraGrenade1(__int64 a1)
    {
        *(bool*)(convars::sv_grenade_trajectory_prac_pipreview + 88) = config::gameplay::camera_grenade;
        CameraGrenade1(a1);
        *(bool*)(convars::sv_grenade_trajectory_prac_pipreview + 88) = false;
    }


    inline const char**(__fastcall* GetModelPath)(__int64 a1, const char** a2);
    const char** __fastcall hkGetModelPath(__int64 a1, const char** a2);

    inline __int64 (*Regerateweaponskins)();
    inline __int64 hkRegerateweaponskins()
    {
        return Regerateweaponskins();
    }
}