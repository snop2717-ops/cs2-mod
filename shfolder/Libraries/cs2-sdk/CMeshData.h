#pragma once
#include "pch.h"
// Adjust these offsets if your dump is different
constexpr std::ptrdiff_t OFF_SCENE_OBJECT_OWNER = 0xB8; // or 0xC0
constexpr std::ptrdiff_t OFF_ENTITY_IDENTITY = 0x10;    // CEntityInstance::m_pEntity
constexpr std::ptrdiff_t OFF_DESIGNER_NAME = 0x20;      // CEntityIdentity::m_designerName
constexpr std::ptrdiff_t OFF_SAO_OWNER = 0xB8;       // CSceneAnimatableObject::hOwner  (sometimes 0xC0)

struct CMeshData
{
    char pad_00[0x18];             // 0x00
    uintptr_t pSceneAnimatableObj; // 0x18 -> Points to CSceneAnimatableObject
    uintptr_t pMaterial;           // 0x20
    uintptr_t pMaterial2;          // 0x28
    // ... rest of the structure is trailing pad/color
};