#include "pch.h"

void __fastcall hooks::hkSceneNodes(int** a1, __int64 a2, __int64 a3)
{
    if (a1 && *a1)
    {
        const int count = **a1;
        void* pMemory = *(void**)((uint8_t*)*a1 + 0x08);

        if (pMemory)
        {
            constexpr size_t kObjSize = 0x90;

            for (int i = 0; i < count; ++i)
            {
                uint8_t* obj = (uint8_t*)pMemory + (size_t)i * kObjSize;
                if (!obj)
                    break;

                void* modelHandle = *(void**)(obj + 0x80);
                if (modelHandle)
                {
                    void* mid = *(void**)((uint8_t*)modelHandle + 0x08);
                    const char* name = nullptr;
                    if (mid)
                    {
                        const char* s2 = *(const char**)mid;
                        if (s2)
                            name = s2;
                    }
                    if (name)
                    {
                        if (!config::graphics::enableskybox && strstr(name, "skybox"))
                        {
                            *(void**)(obj + cs2_dumper::schemas::worldrenderer_dll::SceneObject_t::m_renderableModel) = nullptr;
                            *(void**)(obj + cs2_dumper::schemas::worldrenderer_dll::SceneObject_t::m_renderable) = nullptr;
                        }

                        if (!config::graphics::enablemapoptimization && strstr(name, "water"))
                        {
                            *(void**)(obj + cs2_dumper::schemas::worldrenderer_dll::SceneObject_t::m_renderableModel) = nullptr;
                            *(void**)(obj + cs2_dumper::schemas::worldrenderer_dll::SceneObject_t::m_renderable) = nullptr;
                        }
                    }
                }
            }
        }
    }

    SceneNodes(a1, a2, a3);
}