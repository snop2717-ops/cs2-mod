#pragma once
#include "pch.h"

namespace cs2_sdk
{
	namespace offsets
	{
		inline uintptr_t clientBase = 0;
		inline uintptr_t particlesBase = 0;
		inline uintptr_t d3d11Base = 0;
		inline uintptr_t engineBase = 0;
        inline uintptr_t meshsystemBase = 0;
		inline uintptr_t soundsystemBase = 0;
        inline uintptr_t scenesytemBase = 0;
        inline uintptr_t serverbase = 0;
        inline uintptr_t tier0base = 0;
        inline uintptr_t worldrendererbase = 0;
        inline uintptr_t filesystem_stdiobase = 0;
        inline uintptr_t resourcesystembase = 0;
        inline uintptr_t SDL3base = 0;
        inline uintptr_t vphysics2base = 0;
        inline uintptr_t materialbase = 0;
        inline uintptr_t renderersystemdx11base = 0;
        inline uintptr_t animationsystembase = 0;
        inline uintptr_t panorama = 0;
        inline uintptr_t avutil56 = 0;
		namespace interfaces
		{
			inline uintptr_t g_client = 0;
			inline uintptr_t g_engine = 0;
            inline uintptr_t g_schema = 0;
            inline uintptr_t g_material = 0;
            inline uintptr_t g_resource = 0;
		}

		inline void loaddlls()
		{
			while (!(clientBase = (uintptr_t)GetModuleHandleA("client.dll")));
			while (!(d3d11Base = (uintptr_t)GetModuleHandleA("d3d11.dll")));
			while (!(engineBase = (uintptr_t)GetModuleHandleA("engine2.dll")));
			while (!(particlesBase = (uintptr_t)GetModuleHandleA("particles.dll")));
			while (!(soundsystemBase = (uintptr_t)GetModuleHandleA("soundsystem.dll")));
            while (!(scenesytemBase = (uintptr_t)GetModuleHandleA("scenesystem.dll")));
            while (!(serverbase = (uintptr_t)GetModuleHandleA("server.dll")));
            while (!(tier0base = (uintptr_t)GetModuleHandleA("tier0.dll")));
            while (!(worldrendererbase = (uintptr_t)GetModuleHandleA("worldrenderer.dll")));
            while (!(filesystem_stdiobase = (uintptr_t)GetModuleHandleA("filesystem_stdio.dll")))
                ;
            while (!(meshsystemBase = (uintptr_t)GetModuleHandleA("meshsystem.dll")))
                ;
            while (!(resourcesystembase = (uintptr_t)GetModuleHandleA("resourcesystem.dll")))
                ;
            while (!(SDL3base = (uintptr_t)GetModuleHandleA("SDL3.dll")))
                ;
            while (!(vphysics2base = (uintptr_t)GetModuleHandleA("vphysics2.dll")))
                ;

            while (!(materialbase = (uintptr_t)GetModuleHandleA("materialsystem2.dll")))
                ;
            while (!(renderersystemdx11base = (uintptr_t)GetModuleHandleA("rendersystemdx11.dll")))
                ;
            while (!(animationsystembase = (uintptr_t)GetModuleHandleA("animationsystem.dll")))
                ;
            while (!(panorama = (uintptr_t)GetModuleHandleA("panorama.dll")))
                ;
            while (!(avutil56 = (uintptr_t)GetModuleHandleA("libavutil-56.dll")))
                ;
		}
		inline void loadinterfaces()
		{
			while (!(interfaces::g_client = (uintptr_t)GetInterface<void>("Source2Client002", "client.dll")));
			while (!(interfaces::g_engine = (uintptr_t)GetInterface<void>("Source2EngineToClient001", "engine2.dll")));
            while (!(interfaces::g_resource = (uintptr_t)GetInterface<void>("ResourceSystem013", "resourcesystem.dll")))
                ;
            while (!(interfaces::g_schema = (uintptr_t)GetInterface<void>("SchemaSystem_001", "schemasystem.dll")))
                ;
            while (!(interfaces::g_material = (uintptr_t)GetInterface<void>("VMaterialSystem2_001", "materialsystem2.dll")))
                ;
		}
	}
}