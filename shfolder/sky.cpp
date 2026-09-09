#include "pch.h"

 void* hooks::hkChangeWorldSkyBox(void* scene_system, void* material_wrapper, void* scene_world)
{
     UpdateSky();
     
    return ChangeWorldSkyBox(scene_system, material_wrapper, scene_world);
}
