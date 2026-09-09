#pragma once

class C_INIT_PositionOffset
{
public:
    char pad_0000[0x1E0];                                // 0x0 → 0x1E0

    Vector m_OffsetMin;                    // 0x1E0
    // size: 0x6B8

    Vector m_OffsetMax;                    // 0x898
    // size: 0x6B8

    void* m_TransformInput;            // 0xF50
    // size: 0x68

    bool m_bLocalCoords;                                 // 0xFB8
    bool m_bProportional;                                // 0xFB9
    char pad_0xFBA[0x2];                                 // 0xFBA → 0xFBC

    void* m_randomnessParameters; // 0xFBC
};