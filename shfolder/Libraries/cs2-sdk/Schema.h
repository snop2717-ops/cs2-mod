#pragma once
#include <cstdint>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <cstdio>
#include <thread>
#include <chrono>

// ------------------------------------------------------------
// Schema structures
// ------------------------------------------------------------
struct CSchemaType;
struct CSchemaClassInfo;
struct CSchemaSystemTypeScope;

struct CSchemaField
{
    const char* m_szName;     // 0x00
    CSchemaType* m_pType;     // 0x08
    int32_t m_nOffset;        // 0x10
    int32_t m_nMetadataCount; // 0x14
    void* m_pMetadata;        // 0x18
};

struct CSchemaClassInfo
{
    void* m_pBase;                  // 0x00
    const char* m_szName;           // 0x08
    const char* m_szBinaryName;     // 0x10
    const char* m_szModuleName;     // 0x18
    int32_t m_nSize;                // 0x20
    int16_t m_nNumFields;           // 0x24
    int16_t m_nStaticMetadataCount; // 0x26
    char pad_0028[0x2];
    uint8_t m_nAlignment;        // 0x2A
    uint8_t m_bHasBaseClass;     // 0x2B
    int16_t m_nTotalClassSize;   // 0x2C
    int16_t m_nDerivedClassSize; // 0x2E
    CSchemaField* m_pFields;     // 0x30
    char pad_0038[0x8];
    void* m_pBaseClasses;                 // 0x40
    void* m_pStaticMetadata;              // 0x48
    CSchemaSystemTypeScope* m_pTypeScope; // 0x58
    CSchemaType* m_pType;                 // 0x60
};

// ------------------------------------------------------------
// UtlMemoryPool / UtlTsHash
// ------------------------------------------------------------
struct UtlMemoryPool
{
    int32_t m_nBlockSize;       // 0x00
    int32_t m_nBlocksAllocated; // 0x04
    int32_t m_nPeakAllocated;   // 0x08
    int32_t m_nFreeCount;       // 0x0C
    char pad_0010[0x50];        // buckets at 0x60
};

template <typename T>
struct UtlTsHashFixedData
{
    uint64_t m_uiKey;               // 0x00
    UtlTsHashFixedData<T>* m_pNext; // 0x08
    T* m_pData;                     // 0x10
};

template <typename T>
struct UtlTsHashBucket
{
    uintptr_t m_AddLock;                        // 0x00
    UtlTsHashFixedData<T>* m_pFirst;            // 0x08
    UtlTsHashFixedData<T>* m_pFirstUncommitted; // 0x10
};

template <typename T, size_t BUCKET_COUNT = 256>
struct UtlTsHash
{
    UtlMemoryPool m_EntryMem;                   // 0x00
    UtlTsHashBucket<T> m_Buckets[BUCKET_COUNT]; // 0x60
};

// ------------------------------------------------------------
// Type Scope & Schema System
// ------------------------------------------------------------
struct CSchemaSystemTypeScope
{
    char pad_0000[0x8];
    char m_szName[256];                          // 0x08
    CSchemaSystemTypeScope* m_pGlobalScope;      // 0x108
    char pad_0110[0x450];                        // 0x110 → 0x560
    UtlTsHash<CSchemaClassInfo> m_ClassBindings; // 0x560
};

struct CSchemaSystem
{
    char pad_0000[0x190];
    struct
    {
        int32_t m_nSize;
        int32_t m_nCapacity;
        CSchemaSystemTypeScope** m_pElements;
    } m_TypeScopes; // 0x190
    char pad_01A0[0xE0];
    int32_t m_nRegistrationCount; // 0x280
};

// ------------------------------------------------------------
// Result containers
// ------------------------------------------------------------
using FieldMap = std::unordered_map<std::string, int32_t>;
using ClassMap = std::unordered_map<std::string, FieldMap>;
using ModuleMap = std::unordered_map<std::string, ClassMap>;

inline ModuleMap all_schemas;

// ------------------------------------------------------------
// GetClassBindings
// ------------------------------------------------------------
inline std::vector<CSchemaClassInfo*> GetClassBindings(CSchemaSystemTypeScope* pScope)
{
    std::vector<CSchemaClassInfo*> result;
    auto& hash = pScope->m_ClassBindings;
    std::unordered_set<uintptr_t> seen;

    for (size_t b = 0; b < 256; ++b)
    {
        UtlTsHashFixedData<CSchemaClassInfo>* lists[2] = {
            hash.m_Buckets[b].m_pFirst,
            hash.m_Buckets[b].m_pFirstUncommitted
        };

        for (auto* node : lists)
        {
            while (node)
            {
                if (node->m_pData && seen.insert(reinterpret_cast<uintptr_t>(node->m_pData)).second)
                    result.push_back(node->m_pData);

                node = node->m_pNext;
            }
        }
    }

    return result;
}

// ------------------------------------------------------------
// Main dump
// ------------------------------------------------------------
inline void DumpAllSchemaOffsets(CSchemaSystem* pSchemaSystem)
{
    all_schemas.clear();

    const int scopeCount = pSchemaSystem->m_TypeScopes.m_nSize;

    for (int i = 0; i < scopeCount; ++i)
    {
        CSchemaSystemTypeScope* pScope = pSchemaSystem->m_TypeScopes.m_pElements[i];
        if (!pScope || !pScope->m_szName[0])
            continue;

        const std::string moduleName = pScope->m_szName;
        auto classes = GetClassBindings(pScope);

        for (CSchemaClassInfo* pClass : classes)
        {
            if (!pClass || !pClass->m_szName || !pClass->m_pFields)
                continue;

            FieldMap& fields = all_schemas[moduleName][pClass->m_szName];

            for (int16_t f = 0; f < pClass->m_nNumFields; ++f)
            {
                const CSchemaField& field = pClass->m_pFields[f];
                if (field.m_szName)
                    fields[field.m_szName] = field.m_nOffset;
            }
        }
    }
}

// ------------------------------------------------------------
// Wait until client.dll appears
// ------------------------------------------------------------
inline void DumpSchemasWhenReady(CSchemaSystem* pSchemaSystem)
{
    while (true)
    {
        DumpAllSchemaOffsets(pSchemaSystem);

        if (all_schemas.count("client.dll") || all_schemas.count("client"))
            return;
    }
}

inline int32_t GetOffset(const char* module, const char* className, const char* field)
{
    auto mit = all_schemas.find(module);
    if (mit == all_schemas.end())
        return 0;

    auto cit = mit->second.find(className);
    if (cit == mit->second.end())
        return 0;

    auto fit = cit->second.find(field);
    return fit != cit->second.end() ? fit->second : 0;
}