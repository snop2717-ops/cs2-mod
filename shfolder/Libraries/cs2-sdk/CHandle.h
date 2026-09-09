#pragma once
#include "pch.h"
namespace cs2_sdk
{
    struct CHandle
    {
        uint32_t m_Index;
    };

    struct C_NetworkUtlVectorBase
    {
        uint32_t m_Size;
        uint32_t m_Padding;           // often 0 or capacity
        CHandle* m_Data;              // or uint32_t* depending on dump
    };
}