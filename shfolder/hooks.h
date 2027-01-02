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

    class MMCSSPriority
    {
        HANDLE handle = nullptr;

      public:
        MMCSSPriority()
        {
            DWORD index = 0;

            handle = AvSetMmThreadCharacteristicsW(
                L"Games", &index);

            if (handle)
                AvSetMmThreadPriority(
                    handle, AVRT_PRIORITY_CRITICAL);
        }

        ~MMCSSPriority()
        {
            if (handle)
                AvRevertMmThreadCharacteristics(handle);
        }

        MMCSSPriority(const MMCSSPriority&) = delete;
        MMCSSPriority& operator=(const MMCSSPriority&) = delete;
    };
 
    inline void (__fastcall* MainLoop)(__int64 a1, __int64 a2, __int64 a3, __int64 a4);
 
    inline void __fastcall hkMainLoop(
        __int64 a1, __int64 a2, __int64 a3, __int64 a4)
    {
        thread_local MMCSSPriority mmcss;
        MainLoop(a1, a2, a3, a4);
    }
    inline void __fastcall optimized_BuildFlagBitmask(uint32_t mask, const uint32_t* flags,
                                              int count, uint32_t* out)
    {
        if (count <= 0) return;

        const __m128i m = _mm_set1_epi32((int)mask);
        const __m128i zero = _mm_setzero_si128();

        auto half = [&](const uint32_t* p) -> uint32_t { // 16 elements -> 16 bits
            auto test = [&](int k)
            {
                __m128i v = _mm_loadu_si128((const __m128i*)(p + k));
                return _mm_cmpeq_epi32(_mm_and_si128(v, m), zero);
            };
            __m128i a = _mm_packs_epi32(test(0), test(4));
            __m128i b = _mm_packs_epi32(test(8), test(12));
            return ~_mm_movemask_epi8(_mm_packs_epi16(a, b)) & 0xFFFFu;
        };

        int i = 0;
        for (; i <= count - 32; i += 32)
        {
            uint32_t bits = half(flags + i) | (half(flags + i + 16) << 16);
            if (bits) out[i >> 5] |= bits;
        }

        uint32_t bits = 0; // remaining 0-31
        for (int k = 0; i + k < count; ++k)
            bits |= (uint32_t)((flags[i + k] & mask) != 0) << k;
        if (bits) out[i >> 5] |= bits;
    }

    inline int (*initFilter)(int16_t**, int32_t**, int*, int, int, int, int,
                                       int, int, int, void*, void*, double*, int, int);
    inline void* (*av_malloc)(size_t);
    inline void (*av_free)(void*);

    typedef struct
    {
        int xInc, srcW, dstW, filterAlign, one, flags, cpu_flags, srcPos, dstPos;
        double param[2];
    } Key;

    typedef struct
    {
        Key key;
        int16_t* filter;
        int32_t* pos;
        int size;
    } Entry;

#define SLOTS 64
    inline Entry cache[SLOTS];
    inline unsigned next_slot;
    inline SRWLOCK lock = SRWLOCK_INIT;

    inline int optimizedInitFilter(int16_t** outFilter, int32_t** filterPos,
                                 int* outFilterSize, int xInc, int srcW, int dstW,
                                 int filterAlign, int one, int flags, int cpu_flags,
                                 void* srcFilter, void* dstFilter, double* param,
                                 int srcPos, int dstPos)
    {
        /* custom user filters are rare: don't cache them */
        int cacheable = !srcFilter && !dstFilter;
        size_t rows = (size_t)dstW + 3;
        Key key;

        memset(&key, 0, sizeof key); /* padding must compare equal */
        key.xInc = xInc;
        key.srcW = srcW;
        key.dstW = dstW;
        key.filterAlign = filterAlign;
        key.one = one;
        key.flags = flags;
        key.cpu_flags = cpu_flags;
        key.srcPos = srcPos;
        key.dstPos = dstPos;
        memcpy(key.param, param, sizeof key.param);

        if (cacheable)
        {
            AcquireSRWLockShared(&lock);
            for (int i = 0; i < SLOTS; i++)
            {
                Entry* e = &cache[i];
                if (!e->filter || memcmp(&e->key, &key, sizeof key))
                    continue;

                size_t fbytes = rows * e->size * sizeof(int16_t);
                size_t pbytes = rows * sizeof(int32_t);
                int16_t* f = (int16_t*)av_malloc(fbytes);
                int32_t* p = (int32_t*)av_malloc(pbytes);

                if (f && p)
                {
                    memcpy(f, e->filter, fbytes);
                    memcpy(p, e->pos, pbytes);
                    *outFilter = f;
                    *filterPos = p;
                    *outFilterSize = e->size;
                    ReleaseSRWLockShared(&lock);
                    return 0;
                }
                av_free(f);
                av_free(p);
                break;
            }
            ReleaseSRWLockShared(&lock);
        }

        int ret = initFilter(outFilter, filterPos, outFilterSize, xInc, srcW,
                                  dstW, filterAlign, one, flags, cpu_flags,
                                  srcFilter, dstFilter, param, srcPos, dstPos);
        if (ret < 0 || !cacheable)
            return ret;

        size_t fbytes = rows * *outFilterSize * sizeof(int16_t);
        size_t pbytes = rows * sizeof(int32_t);
        int16_t* f = (int16_t*)malloc(fbytes);
        int32_t* p = (int32_t*)malloc(pbytes);
        if (!f || !p)
        {
            free(f);
            free(p);
            return ret;
        }
        memcpy(f, *outFilter, fbytes);
        memcpy(p, *filterPos, pbytes);

        AcquireSRWLockExclusive(&lock);
        Entry* e = &cache[next_slot++ % SLOTS];
        free(e->filter);
        free(e->pos);
        e->key = key;
        e->filter = f;
        e->pos = p;
        e->size = *outFilterSize;
        ReleaseSRWLockExclusive(&lock);
        return ret;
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