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
struct RenderContext_t
{
    struct
    {
        int m_nSize;
        void** m_pElements;
    } sceneObjects;
};

#pragma pack(push, 1)
struct AggregateObjectEntry_t
{
    int32_t meshCount;  // +0x00 (Valid count: 1, 3, 5, 24...)
    uint32_t flags;     // +0x04
    uint8_t pad0[0xCC]; // +0x08 -> +0xD4 (Padding up to model resource)

    void* pModelResource;  // +0xD4 / ~0xD0 (Actual CModel/Resource pointer)
    void* pRenderMeshDesc; // +0xDC / ~0xE0 (Draw call/Mesh descriptor)

    uint8_t pad1[0x0C]; // +0xE4 -> 0xF0 (Aligns struct size to 240 bytes)
};
#pragma pack(pop)
// Represents an entry in the aggregate scene group
struct AggregateSceneEntry_t
{
    uint64_t unknown_00;
    uint32_t flags;    // Offset +0x08/0x10
    uint32_t handleId; // Resource or Draw Handle
    uint64_t unknown_18;
    Vector mins; // Offset +0x20
    Vector maxs; // Offset +0x2C (or +0x28 depending on alignment)
};
static_assert(sizeof(AggregateObjectEntry_t) == 0xF0, "AggregateObjectEntry_t size must be 0xF0 (240 bytes)");
struct AggregateSceneGroup_t
{
    uint8_t pad0[32];
    uint32_t indexCount;
    uint8_t pad1[12];
    uint32_t objectCount;
    uint8_t pad2[4];
    AggregateObjectEntry_t* pObjects;
};

// Helper function to safely read the model asset path string
inline const char* GetModelName(void* pModelResource)
{
    if (!pModelResource)
        return nullptr;

    // Offset 0x00 points to the underlying RenderResource / CModel
    uintptr_t pRenderResource = *reinterpret_cast<uintptr_t*>(pModelResource);
    if (!pRenderResource)
        return nullptr;

    // Source 2 Model Asset Name string pointer is at offset 0x08 (or 0x10 depending on build)
    const char* pszModelName = *reinterpret_cast<const char**>(pRenderResource + 0x08);

    // Alternative fallback for direct string buffer offsets in some Source 2 builds:
    if (!pszModelName || IsBadReadPtr(pszModelName, 1))
    {
        pszModelName = *reinterpret_cast<const char**>(pRenderResource + 0x10);
    }

    if (pszModelName && !IsBadReadPtr(pszModelName, 1))
        return pszModelName;

    return nullptr;
}