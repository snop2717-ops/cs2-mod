#pragma once
#include "pch.h"

inline std::vector<ID3D11PixelShader*> sky_obj;
inline std::vector<ID3D11PixelShader*> weapon_obj;

uint32_t hooks::hk_create_ps(shader_object* shader, const uint8_t* code, int32_t size)
{
    auto result = create_ps(shader, code, size);

    const char* text = &shader->name;

    if (strstr(text, "sky.vfx"))
    {
        sky_obj.push_back(shader->object);
    }
    if (strstr(text, "csgo_weapon.vfx"))
    {
        weapon_obj.push_back(shader->object);
    }

    return result;
}