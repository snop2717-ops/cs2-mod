#pragma once
#include <limits>
#include <string>
#include <cstdint>

#include "Vector.h"
#undef max

template <typename T>
struct RepeatedPtrField_t
{
    struct Rep_t
    {
        int nAllocatedSize;
        T* tElements[(std::numeric_limits<int>::max() - 2 * sizeof(int)) / sizeof(void*)];
    };
    void* pArena;
    int nCurrentSize;
    int nTotalSize;
    Rep_t* pRep;
};
class CTinyMoveStepData
{
public:
    float flWhen;                    // 0x0000
    char pad_0004[0x4];              // 0x0004
    std::uint64_t nButton;           // 0x0008
    bool bPressed;                   // 0x0010
    char pad_0011[0x7];              // 0x0011
}; // Size: 0x0018

class CMoveStepButtons
{
public:
    std::uint64_t nKeyboardPressed;     // 0x0000
    std::uint64_t nMouseWheelPressed;   // 0x0008
    std::uint64_t nUnPressed;           // 0x0010
    std::uint64_t nKeyboardCopy;        // 0x0018
}; // Size: 0x0020

class CExtendedMoveData : public CMoveStepButtons
{
public:
    float flForwardMove;                    // 0x0020
    float flSideMove;                       // 0x0024
    float flUpMove;                         // 0x0028
    std::int32_t nMouseDeltaX;              // 0x002C
    std::int32_t nMouseDeltaY;              // 0x0030
    std::int32_t nAdditionalStepMovesCount; // 0x0034
    CTinyMoveStepData tinyMoveStepData[12]; // 0x0038
    Vector vecViewAngle;                  // 0x0158
    std::int32_t nTargetHandle;             // 0x0164
}; // Size: 0x0168

class CSubtickInput
{
public:
    uint64_t nButton;               // 0x18
    bool bPressed;                  // 0x20
    char pad_0021[0x3];             // 0x0021
    float flWhen;                   // 0x24
    float flAnalogForwardDelta;     // 0x28
    float flAnalogLeftDelta;        // 0x2C
};

struct CCSInputMessage
{
    int32_t m_frame_tick_count;         // 0x0000
    float m_frame_tick_fraction;        // 0x0004
    int32_t m_player_tick_count;        // 0x0008
    float m_player_tick_fraction;       // 0x000C
    QAngle m_view_angles;             // 0x0010
    QAngle m_shoot_position;          // 0x001C
    int32_t m_target_index;             // 0x0028
    QAngle m_target_head_position;    // 0x002C
    QAngle m_target_abs_origin;       // 0x0038
    QAngle m_target_angle;            // 0x0044
    int32_t m_sv_show_hit_registration; // 0x0050
    int32_t m_entry_index_max;          // 0x0054
    int32_t m_index_idk;                // 0x0058
};

class CCSGOInput
{
public:
    char pad_0000[592];                 // 0x0000
    bool bBlockShot;                    // 0x0250
    bool bInThirdPerson;                // 0x0251
    char pad_0252[6];                   // 0x0252
    QAngle angThirdPersonAngles;      // 0x0258
    char pad_0264[20];                  // 0x0264
    uint64_t nKeyboardPressed;          // 0x0278
    uint64_t nMouseWheelPressed;        // 0x0280
    uint64_t nUnPressed;                // 0x0288
    uint64_t nKeyboardCopy;             // 0x0290
    float flForwardMove;                // 0x0298
    float flSideMove;                   // 0x029C
    float flUpMove;                     // 0x02A0
    Vector2D nMousePos;               // 0x02A4
    int32_t SubticksCount;              // 0x02AC
    CSubtickInput Subticks[12];         // 0x02B0
    Vector vecViewAngle;              // 0x03D0
    int32_t nTargetHandle;              // 0x03DC
    char pad_03E0[560];                 // 0x03E0
    int32_t nAttackStartHistoryIndex1;  // 0x0610
    int32_t nAttackStartHistoryIndex2;  // 0x0614
    int32_t nAttackStartHistoryIndex3;  // 0x0618
    char pad_061C[4];                   // 0x061C
    int32_t MessageSize;                // 0x0620
    char pad_0624[4];                   // 0x0624
    CCSInputMessage* Message;           // 0x0628
};

class CBasePB
{
public:
    char pad_0000[0x8];         // 0x00 VTABLE
    std::uint32_t nHasBits;     // 0x08
    std::uint64_t nCachedBits;  // 0x0C
}; // Size: 0x18

class CMsgQAngle : public CBasePB
{
public:
    QAngle angValue; // 0x18
}; // Size: 0x28

class CMsgVector : public CBasePB
{
public:
    Vector4D vecValue; // 0x18
}; // Size: 0x28

class CCSGOInterpolationInfoPB : public CBasePB
{
public:
    float flFraction; // 0x18
    int nSrcTick;     // 0x1C
    int nDstTick;     // 0x20
}; // Size: 0x28

class CCSGOInterpolationInfoPB_CL : public CBasePB
{
public:
    float m_flFraction; // 0x18
}; // Size: 0x20

class CCSGOInputHistoryEntryPB : public CBasePB
{
public:
    CMsgQAngle* pViewAngles;                    // 0x18
    CCSGOInterpolationInfoPB_CL* cl_interp;     // 0x20
    CCSGOInterpolationInfoPB* sv_interp0;       // 0x28
    CCSGOInterpolationInfoPB* sv_interp1;       // 0x30
    CCSGOInterpolationInfoPB* player_interp;    // 0x38
    CMsgVector* pShootPosition;                 // 0x40
    CMsgVector* pTargetHeadPositionCheck;       // 0x48
    CMsgVector* pTargetAbsPositionCheck;        // 0x50
    CMsgQAngle* pTargetAngPositionCheck;        // 0x58
    int nRenderTickCount;                       // 0x60
    float flRenderTickFraction;                 // 0x64
    int nPlayerTickCount;                       // 0x68
    float flPlayerTickFraction;                 // 0x6C
    int nFrameNumber;                           // 0x70
    int nTargetEntIndex;                        // 0x74
}; // Size: 0x78

struct CInButtonStatePB : CBasePB
{
    std::uint64_t nValue;        // 0x18
    std::uint64_t nValueChanged; // 0x20
    std::uint64_t nValueScroll;  // 0x28
}; // Size: 0x30

struct CSubtickMoveStep : CBasePB
{
    std::uint64_t nButton;              // 0x18
    bool bPressed;                      // 0x20
    char pad_0021[0x3];                 // 0x0021
    float flWhen;                       // 0x24
    float flAnalogForwardDelta;         // 0x28
    float flAnalogLeftDelta;            // 0x2C
}; // Size: 0x30

class CBaseUserCmdPB : public CBasePB
{
public:
    RepeatedPtrField_t<CSubtickMoveStep> subtickMovesField;   // 0x18
    std::string* strMoveCrc;                                  // 0x30
    CInButtonStatePB* pInButtonState;                         // 0x38
    CMsgQAngle* pViewAngles;                                  // 0x40
    std::int32_t nLegacyCommandNumber;                        // 0x48
    std::int32_t nClientTick;                                 // 0x4C
    float flForwardMove;                                      // 0x50
    float flSideMove;                                         // 0x54
    float flUpMove;                                           // 0x58
    std::int32_t nImpulse;                                    // 0x5C
    std::int32_t nWeaponSelect;                               // 0x60
    std::int32_t nRandomSeed;                                 // 0x64
    std::int32_t nMousedX;                                    // 0x68
    std::int32_t nMousedY;                                    // 0x6C
    std::uint32_t nConsumedServerAngleChanges;                // 0x70
    std::int32_t nCmdFlags;                                   // 0x74
    std::uint32_t nPawnEntityHandle;                          // 0x78
}; // Size: 0x80

class CCSGOUserCmdPB
{
public:
    std::uint32_t nHasBits = 0;                                   // 0x00
  std::uint64_t nCachedSize = 0;                                  // 0x04
    RepeatedPtrField_t<CCSGOInputHistoryEntryPB> inputHistoryField; // 0x08
  CBaseUserCmdPB* pBaseCmd = 0;                                   // 0x20
    bool bLeftHandDesired = 0;                                      // 0x28
  bool bIsPredictingBodyShotFX = 0;                               // 0x29
    bool bIsPredictingHeadShotFX = 0;                               // 0x2A
  bool bIsPredictingKillRagdolls = 0;                             // 0x2B
    std::int32_t nAttack3StartHistoryIndex = 0;                     // 0x2C
  std::int32_t nAttack1StartHistoryIndex = 0;                     // 0x30
    std::int32_t nAttack2StartHistoryIndex = 0;                     // 0x34
}; // Size: 0x40

struct CInButtonState
{
public:
    char pad_0000[0x8];          // 0x0 VTABLE
  std::uint64_t nValue = 0;    // 0x08
    std::uint64_t nValueChanged = 0; // 0x10
  std::uint64_t nValueScroll = 0;  // 0x18
}; // Size: 0x20

class CUserCmd
{
public:
    char pad_0000[0x8];          // 0x0 VTABLE
    char pad_0008[0x10];         // 0x8
    CCSGOUserCmdPB csgoUserCmd;  // 0x18
    CInButtonState nButtons;     // 0x58
    char pad_0078[0x10];         // 0x78
    bool bHasBeenPredicted = 0;  // 0x88
    char pad_0089[0xF];          // 0x89
}; // Size: 0x98