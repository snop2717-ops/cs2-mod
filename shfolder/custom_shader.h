#pragma once
#include "pch.h"


enum class ShaderObjType
{
    Sky = 0,
    Weapon = 1
};

struct ShaderObj
{
    ShaderObjType type;
    ID3D11PixelShader* handle = nullptr;
};

inline std::vector<ShaderObj> shader_obj;

uint32_t hooks::hk_create_ps(
    shader_object* shader,
    const uint8_t* code,
    int32_t size)
{
    auto result = create_ps(shader, code, size);

    const char* text = &shader->name;

    if (strstr(text, "sky.vfx"))
    {
        shader_obj.push_back({ ShaderObjType::Sky, shader->object });
    }
    if (strstr(text, "csgo_weapon.vfx"))
    {
        shader_obj.push_back({ ShaderObjType::Weapon, shader->object });
    }

    return result;
}