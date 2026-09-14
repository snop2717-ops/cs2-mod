#pragma once
#include "pch.h"


// Перечисление типов данных KV3 в Source 2
enum EKV3Type : uint8_t
{
    KV3_TYPE_INVALID = 0,
    KV3_TYPE_NULL,
    KV3_TYPE_BOOL,
    KV3_TYPE_INT,
    KV3_TYPE_UINT,
    KV3_TYPE_DOUBLE,
    KV3_TYPE_STRING,
    KV3_TYPE_BINARY_BLOB,
    KV3_TYPE_ARRAY,
    KV3_TYPE_TABLE
};

// Перечисление флагов KV3 (важно для ссылок на ресурсы)
enum EKV3Flags : uint32_t
{
    KV3_FLAG_NONE = 0,
    KV3_FLAG_RESOURCE_REFERENCE = 1 << 0, // Соответствует "resource:" префиксу
    KV3_FLAG_MULTILINE_STRING = 1 << 1,   // Соответствует тройным кавычкам """
    KV3_FLAG_RESOURCE_NAME = 1 << 2,
    KV3_FLAG_PANORAMA = 1 << 3,
    KV3_FLAG_SOUND_EVENT = 1 << 4
};

// Базовая структура узла KV3 (внутреннее представление значения)
struct KV3Value_t
{
    union
    {
        bool m_bValue;
        int64_t m_iValue;
        uint64_t m_uValue;
        double m_flValue;
        const char* m_szString; // Для строк (и путей с флагом resource)
        void* m_pBlobData;      // Для бинарных данных (блоб)
        void* m_pSubCollection; // Указатель на массив (CUtlVector) или подтаблицу
    } m_Value;

    EKV3Type m_iType;   // Тип данных текущего узла
    uint8_t m_unPad[3]; // Выравнивание структуры в памяти (padding)
    EKV3Flags m_iFlags; // Флаги (здесь указывается KV3_FLAG_RESOURCE_REFERENCE)
};

// Структура элемента таблицы KV3 (пара "Ключ = Значение")
struct KV3Member_t
{
    const char* m_szName; // Имя ключа (например, "g_tSkyTexture")
    KV3Value_t m_Value;   // Структура самого значения
};

// Главный контекст/контейнер KeyValues3, который вы передаете в CreateMaterial
class CKeyValues3Context
{
  public:
    void* m_pAllocator;      // Внутренний аллокатор памяти Valve
    KV3Value_t* m_pRootNode; // Указатель на корневой узел (обычно тип KV3_TYPE_TABLE)
};