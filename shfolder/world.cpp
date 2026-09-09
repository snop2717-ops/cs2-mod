#include "pch.h"
#include <iostream>

void EraseWater(int objectCount, __int64 objectsBase)
{
    for (int i = 0; i < objectCount; i++)
    {
        __int64 entry = objectsBase + 136ull * i;

        __int64& model = *(__int64*)(entry + cs2_dumper::schemas::worldrenderer_dll::SceneObject_t::m_renderableModel);
        __int64& renderable = *(__int64*)(entry + cs2_dumper::schemas::worldrenderer_dll::SceneObject_t::m_renderable);

        if (!model)
            continue;

        __int64 strObj = *(__int64*)(model + 0x8);
        if (!strObj) continue;

        const char* meshName = *(const char**)strObj;
        if (!meshName) continue;

        if (!strstr(meshName, "skybox"))
        {
            model = 0;      
            renderable = 0; 
        }
    }
}

const char* GetNodeName(__int64 a2, int a3)
{
    const char* nodeName = "";

    if (a2 && *(__int64*)(a2 + 40))
    {
        __int64 tableBase = *(__int64*)(*(__int64*)(a2 + 40) + 104);
        if (tableBase)
        {
            const char* namePtr = *(const char**)(tableBase + 80ull * a3 + 72);
            if (namePtr && *namePtr)
                nodeName = namePtr;
        }
    }

    return nodeName;
}



void __fastcall hooks::hkLoadNode(__int64** a1, __int64 a2, int a3, __int64 a4)
{
    if (config::graphics::enablemapoptimization && a1)
    {
        if (strstr(GetNodeName(a2, a3), "de_"))
        {
            EraseWater((*a1)[0], (*a1)[1]);
        }
    }

    LoadNode(a1, a2, a3, a4);
}
