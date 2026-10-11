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
                        if (strstr(name, "de_"))
                        {
                            bool isMiragePrefab = strstr(name, "mirage");
                            bool isDustPrefab = strstr(name, "dust2");
                            bool isNukePrefab = strstr(name, "nuke");
                            bool isVertigoPrefab = strstr(name, "vertigo");
                            bool isAncientPrefab = strstr(name, "ancient");

                            bool isSun = false;

                            if (isMiragePrefab)
                            {
                                isSun = strstr(name, "node000_lr0_c0_s_cb_nomerge153") ||
                                        strstr(name, "node000_lr0_c0_s_cb_nomerge154") ||
                                        strstr(name, "node000_lr0_c0_s_cb_nomerge155");
                            }
                            if (isDustPrefab)
                            {
                                isSun = strstr(name, "node000_lr0_c0_s_nomerge2") ||
                                        strstr(name, "node000_lr0_c0_s_cb_nomerge2");
                            }
                            if (isNukePrefab)
                            {
                                isSun = strstr(name, "node000_lr0_c0_s_cb_nomerge216") ||
                                        strstr(name, "node000_lr0_c0_s_cb_nomerge217");
                            }
                            if (isVertigoPrefab)
                            {
                                isSun = strstr(name, "n0_lr0_c0_s_nomerge15") ||
                                        strstr(name, "node000_lr0_c0_s_nomerge618");
                            }
                            if (isAncientPrefab)
                            {
                                isSun = strstr(name, "node000_lr0_c0_s_nomerge0") ||
                                        strstr(name, "node000_lr0_c0_s_nomerge1") ||
                                        strstr(name, "n0_lr0_c0_s_nomerge0");
                            }

                            bool isSkyBox = strstr(name, "skybox") && !isSun;

                            if (!config::graphics::enablesun && isSun)
                            {
                                *(void**)(obj + cs2_dumper::schemas::worldrenderer_dll::SceneObject_t::m_renderableModel) = nullptr;
                                *(void**)(obj + cs2_dumper::schemas::worldrenderer_dll::SceneObject_t::m_renderable) = nullptr;
                            }

                            if (!config::graphics::enableskybox && isSkyBox)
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
    }

    SceneNodes(a1, a2, a3);
}