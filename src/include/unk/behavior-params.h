// Behaviours whose parameter blocks hold a look/aim mode (t1ps4/src/game/ai/behavior/:
// behavior-move-to.cpp TU 128, behavior-search.cpp TU 144), as seen from their callers.
// NOT an original header.  Owner: o55-gbeh-3 (first author, for behavior-avoid.cpp TU 153 and
// behavior-search-clear-graph.cpp TU 158).  Others may append.  Separate from unk/behavior.h
// because Unk_LookAimStorage lives in unk/game-ai.h, which some behavior.h users cannot include.
// Evidence tags: [V] read/written as described, [N] name from image text, [I] inferred.
#pragma once

#include "unk/behavior.h"
#include "unk/game-ai.h"   // Unk_LookAimStorage

// BehaviorMoveTo (behavior-move-to.cpp TU 128; type id 0xba209099, vtable 0x14817a0, 0x140 bytes,
// type-system.md).  Only what behavior-avoid.cpp uses; close-in-skill.cpp keeps a private copy of
// the parameters as Unk_MoveToParams (proposal: use this one).
class BehaviorMoveTo : public Behavior
{
public:
    struct Params   // 0xd0 bytes [I: stack slot in 0x125ce0]
    {
        Params(U32 typeId);              // 0x10bc90 (0 selects 0xba209099)
        U32                m_typeId;     // +0x00 [V]
        U8                 pad_04[0x0c];
        Unk_Vec4           m_pos;        // +0x10 [V] target, parent space
        U8                 pad_20[0x24];
        float              field_44;     // +0x44 [V] 1.5 by default
        float              field_48;     // +0x48 [V] 0 by default
        I32                field_4c;     // +0x4c [V] 1 by default; passed to sub_010c9c0 (3: keep)
        Unk_LookAimStorage m_lookAim;    // +0x50 [V]
        I32                field_90;     // +0x90 [V] 0
        I32                field_94;     // +0x94 [V] -1
        U8                 pad_98[0x38];
    };
    BehaviorMoveTo(const void* pRawParams);                               // 0x10be60
    virtual ~BehaviorMoveTo();
    void sub_010c9c0(Unk_Npc* pNpc, const Unk_Vec4* pPos, I32 mode);      // 0x10c9c0 retarget (rsi unused)

    U8 data_38[0x108];   // +0x38 UNRESOLVED; size 0x140 [V new 0x140 at 0x125f36]
};


// BehaviorSearch (behavior-search.cpp TU 144; type id 0xb64f0905, vtable 0x14824b8, 0x1b0 bytes,
// type-system.md).  Only what behavior-search-clear-graph.cpp uses.
class BehaviorSearch : public Behavior
{
public:
    struct Params   // <= 0xc0 bytes [I: stack slot in 0x12bd90]
    {
        Params();                        // 0x115500
        U32                m_typeId;     // +0x00 [V] 0xb64f0905
        U8                 field_04_0 : 1;   // +0x04 bit 0 [V]
        U8                 field_04_1 : 1;
        U8                 field_04_2 : 1;   //       bit 2 [V]
        U8                 field_04_3 : 4;   //       (0x50 by default sets bits 4 and 6)
        U8                 field_04_7 : 1;   //       bit 7 [V]
        U8                 pad_05[3];
        I32                field_08;     // +0x08 [V] 0
        U32                pad_0c;
        Unk_LookAimStorage m_lookAim;    // +0x10 [V] search look/aim mode by default
        float              field_50;     // +0x50 [V] 0.04565 (0x3d3afcac) by default
        StringId32         field_54;     // +0x54 [V] search region name id
        U32                field_58;     // +0x58 [V] search graph id (0xffffffff by default)
        U32                pad_5c;
        U8                 field_60[0x60];   // +0x60 UNRESOLVED (+0x60 vec 0, +0x70 -1.0f, +0x80 sub_0220480)
    };
    BehaviorSearch(const void* pRawParams);                 // 0x1155e0 [N]
    virtual ~BehaviorSearch();
    bool sub_0115c50(Unk_Npc* pNpc, float f);               // 0x115c50 (via sub_011f6d0) role UNRESOLVED

    U8 data_38[0x178];   // +0x38 UNRESOLVED; size 0x1b0 [V new 0x1b0 at 0x12be7f]
};
