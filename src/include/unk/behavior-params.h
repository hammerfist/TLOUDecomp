// Behaviours whose parameter blocks hold a look/aim mode (t1ps4/src/game/ai/behavior/:
// behavior-move-to.cpp TU 128, behavior-search.cpp TU 144), as seen from their callers.
// NOT an original header.  Owner: o55-gbeh-3 (first author, for behavior-avoid.cpp TU 153 and
// behavior-search-clear-graph.cpp TU 158).  Others may append.  Separate from unk/behavior.h
// because Unk_LookAimStorage lives in unk/game-ai.h, which some behavior.h users cannot include.
// Evidence tags: [V] read/written as described, [N] name from image text, [I] inferred.
#pragma once

#include "unk/behavior.h"
#include "unk/game-ai.h"   // Unk_LookAimStorage
#include "unk/gamelib-script.h"   // sub_0898520 (Unk_ApHandle)

// BehaviorMoveTo (behavior-move-to.cpp TU 128; type id 0xba209099, vtable 0x14817a0 with 17 slots,
// 0x140 bytes, type-system.md).  Layout from its constructors 0x10bd70 / 0x10be60 and the
// parameter assignment 0x10cc80; filled in by o55-gbeh-4 (TU 128).  close-in-skill.cpp keeps a
// private copy of the parameters as Unk_MoveToParams (proposal: use this one).
// Action-pack handle (TU 895: sub_0898520 constructs it from a pack or NULL, sub_0898540 resolves
// it; the pack's m_mgrId).  A member with a constructor: the call sits in declaration order. [V]
struct Unk_ApHandle
{
    U32 m_value;
    Unk_ApHandle(const void* pAp) { sub_0898520(this, pAp); }
};
class BehaviorMoveTo : public Behavior
{
public:
    // 0xd0 bytes (the behaviour's next member is at +0x110) [V].  No explicit padding members: the
    // assignment 0x10cc80 copies only the fields (typeId and the handle as single dwords).
    struct Params
    {
        Params(U32 typeId);              // 0x10bc90 (0 selects 0xba209099)
        U32                m_typeId;     // +0x00 [V]
        Unk_Vec4           m_pos;        // +0x10 [V] target, parent space (when m_hAp is empty)
        Unk_ApHandle       m_hAp;        // +0x20 [V] target action pack (NULL handle by default)
        Unk_Vec4           field_30;     // +0x30 [V] start position used when field_40 is set
        bool               field_40;     // +0x40 [V] false by default
        float              field_44;     // +0x44 [V] 1.5 by default; done (mode 0) inside this distance of the target
        float              field_48;     // +0x48 [V] 0 by default; distance from the start position (sub_010c1d0)
        I32                field_4c;     // +0x4c [V] 1 by default; move mode when field_44/48 are <= 0 (3: keep)
        Unk_LookAimStorage m_lookAim;    // +0x50 [V]
        U32                field_90;     // +0x90 [V] 0; non-zero: passed to sub_00c0b60 on start
        I32                field_94;     // +0x94 [V] -1; passed to sub_08721b0 / NavMoveParams +0x18
        U32                field_98;     // +0x98 [V] 0; NavMoveParams +0x0c
        float              field_9c;     // +0x9c [V] 1.0; NavMoveParams +0x00
        I32                field_a0;     // +0xa0 [V] 0; frames to wait before the first move order
        Unk_Vec4           field_b0;     // +0xb0 [V] position given to sub_086a680 when field_c0 is set
        bool               field_c0;     // +0xc0 [V] false by default
        U8                 field_c1;     // +0xc1 [V] copied with field_c0 only
    };
    BehaviorMoveTo(const void* pRawParams);                               // 0x10be60
    virtual ~BehaviorMoveTo();                                            // 0x10cc00 / 0x10cc40
    virtual void vf_30(Unk_BehaviorRunner* pNpc, void* pEvent);           // +0x30 0x10cb40 event 0x60a4aeb2
    virtual void vf_50(Unk_Npc* pNpc);                                    // +0x50 0x10c070 Start [N assert]
    virtual void vf_58(Unk_Npc* pNpc);                                    // +0x58 0x10c670 stop
    virtual void vf_60(Unk_Npc* pNpc);                                    // +0x60 0x10c820 update
    virtual void vf_80(const Params* pParams);                            // +0x80 0x10cc80 m_params = *pParams

    static void* TypeFactory(void* pParams, void* pMem);                  // 0x10bd30
    I32      sub_010c1d0(Unk_Npc* pNpc);                                  // 0x10c1d0 move mode for the current distances
    void     sub_010c520(Unk_Npc* pNpc, Unk_LookAimMode* pMode);          // 0x10c520 set the look/aim mode
    void     sub_010c590(Unk_Npc* pNpc);                                  // 0x10c590 issue the move order
    Unk_Vec4 sub_010c6f0(Unk_Npc* pNpc);                                 // 0x10c6f0 target, parent space
    bool     sub_010c950(Unk_Npc* pNpc) const;                            // 0x10c950 still waiting (field_a0)
    void*    sub_010c980();                                               // 0x10c980 target action pack
    void     sub_010c990(Unk_Npc* pNpc, const I32* pDelay);               // 0x10c990 set the start delay
    void     sub_010c9c0(Unk_Npc* pNpc, const Unk_Vec4* pPos, I32 mode);  // 0x10c9c0 retarget to a point
    void     sub_010ca20(Unk_Npc* pNpc, const Unk_ActionPack* pAp, I32 mode);   // 0x10ca20 retarget to a pack
    void     sub_010ca90(float f);                                        // 0x10ca90 field_44 = max(0, f)
    void     sub_010cac0(float f);                                        // 0x10cac0 field_48 = max(0, f)
    void     sub_010caf0(I32 mode);                                       // 0x10caf0 fixed mode, no distances
    void     sub_010cb20(I32 v);                                          // 0x10cb20 set field_94
    bool     sub_010cb80(Unk_Npc* pNpc, Unk_Vec4* pOut) const;            // 0x10cb80 field_b0 if set
    void     sub_010cba0(Unk_Npc* pNpc, const Unk_Vec4* pPos);            // 0x10cba0 set field_b0 (moved > 0.1)
    void     sub_010cbf0();                                               // 0x10cbf0 clear field_c0

protected:
    BehaviorMoveTo(U32 typeId);                                           // 0x10bd70 (BehaviorShootMoving)

public:
    Params   m_params;        // +0x040 [V]
    I32      field_110;       // +0x110 [V] move mode (sub_010c1d0) of the last order
    I32      field_114;       // +0x114 [V] npc clock frame of the last move order (0xc0000000 before)
    U8       pad_118[8];
    Unk_Vec4 m_startPosPs;    // +0x120 [V][N 'IsFinite(m_startPosPs)']
    bool     field_130;       // +0x130 [V] look/aim mode set (priority 2)
    bool     field_131;       // +0x131 [V] sub_00c0b60 applied
    U8       pad_132[2];
    I32      field_134;       // +0x134 [V] npc clock frame the delay counts from
    bool     field_138;       // +0x138 [V] waiting for the delay before the first order
    bool     field_139;       // +0x139 [V] the move order must be reissued
};   // 0x140 [V]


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


// BehaviorAvoid (behavior-avoid.cpp TU 153; type id 0x15a00e3f, vtable 0x1483168, 0x160 bytes,
// type-system.md).  Moved from behavior-avoid.cpp by o55-gai-5 so avoid-skill.cpp (TU 300) can build
// and copy its parameters; layout and roles as reconstructed by o55-gbeh-3.  The parameter
// constructor 0x1235d0 is also called by 0x25c350 and 0x26c8b0.
class BehaviorAvoid : public BehaviorFsm
{
public:
    // 0xb0 bytes [V: members up to +0xa0, 16-byte aligned].  No explicit padding members: the
    // assignment in 0x271250 copies only the fields (typeId and handle as single words). [V]
    struct Params
    {
        U32                   m_typeId;      // +0x00 [V][N]
        Unk_ProcessHandleRec* m_hObjRec;     // +0x08 [V] object to avoid (handle record)
        U32                   m_hObjId;      // +0x10 [V] its process id
        Unk_Vec4              field_20;      // +0x20 [V] point to avoid when there is no object
        Unk_Vec4              field_30;      // +0x30 [V] avoid direction (used when non-zero)
        float                 field_40;      // +0x40 [V] radius (6.0)
        float                 field_44;      // +0x44 [V] margin (1.0): blocked when farther than radius - margin
        U8                    field_48_0 : 1;   // +0x48 bit 0 [V] never hurry
        U8                    field_48_1 : 1;   //        bit 1 [V] always hurry (cleared by Reset)
        U8                    field_48_2 : 1;   //        bit 2 [V] no direction: zero-length segment
        U8                    pad_48 : 5;
        float                 field_4c;      // +0x4c [V] copied to the move's +0x44 (1.5)
        float                 field_50;      // +0x50 [V] copied to the move's +0x48 (0)
        alignas(16) Unk_LookAimStorage m_lookAim;   // +0x60 [V] copied to the move (16-byte placement [V], alignas [I])
        I32                   field_a0;      // +0xa0 [V] copied to the move's +0x94 (-1); 2: no turn when blocked

        Params();                            // 0x1235d0
        void Reset();                        // 0x123640 (inlined in its callers)
    };

    class Idle : public Unk_BehaviorFsmState
    {
    public:
        Idle(const Unk_FsmStateDesc* pDesc) : Unk_BehaviorFsmState(pDesc) {}
        virtual ~Idle();
        virtual void OnEnter();
        virtual bool vf_30();
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem);
        BehaviorAvoid* Self() const { return (BehaviorAvoid*)m_pSelf; }
    };

    class Move : public Unk_BehaviorFsmState
    {
    public:
        Move(const Unk_FsmStateDesc* pDesc) : Unk_BehaviorFsmState(pDesc) {}
        virtual ~Move();
        virtual void OnEnter();
        virtual void OnExit();
        virtual bool vf_30();
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem);
        BehaviorAvoid* Self() const { return (BehaviorAvoid*)m_pSelf; }
    };

    BehaviorAvoid(const void* pRawParams);   // 0x125860
    virtual ~BehaviorAvoid();
    virtual void vf_30(Unk_BehaviorRunner* pNpc, void* pEvent);
    virtual void vf_48();
    virtual void vf_50(Unk_Npc* pNpc);
    virtual void vf_58(Unk_Npc* pNpc);
    virtual void vf_60(Unk_Npc* pNpc);

    static void* TypeFactory(void* pParams, void* pMem);
    bool GoIdle();
    bool GoMove();
    bool sub_0125ce0(Unk_Npc* pNpc);

    Params m_params;     // +0x0a0 [V]
    bool   field_150;    // +0x150 [V] set by event 0x693a259d: complete on the next update
    U8     pad_151[3];
    I32    field_154;    // +0x154 [V] npc clock frame when the NPC last stood still in front of the segment
};   // 0x160 [V]

// BehaviorInfectedListen (TU 123, no path; type id 0x21aed58, vtable 0x14811f0, 0x100 bytes,
// type-system.md).  Appended by o55-gai-6 for infected-follow-skill.cpp (TU 287): only the
// parameter block and the constructor, as the caller 0x2581c0 and the constructor 0x109240 show.
class BehaviorInfectedListen : public Behavior
{
public:
    // 0x2a bytes: the constructor copies typeId, +0x10, +0x20 (qword) and +0x28 (word). [V 0x109313]
    struct Params
    {
        Params();                        // 0x1091e0 typeId 0x21aed58, +0x10..+0x29 zeroed
        U32           m_typeId;          // +0x00 [V]
        U32           pad_04[3];
        Unk_SMathVec4 m_pos;             // +0x10 [V] point to listen at (from the skill's event) [I]
        U32           field_20;          // +0x20 [V copied]
        I32           field_24;          // +0x24 [V] 1 from InfectedFollowSkill
        U8            field_28;          // +0x28 [V copied]
        bool          field_29;          // +0x29 [V] the skill's "point received" bit
    };
    BehaviorInfectedListen(const void* pRawParams);   // 0x109240 [N type record]

    U8 pad_38[0x100 - 0x38];   // UNRESOLVED: +0x38 a second vtable pointer (0x1481330), +0xb0 the params
};   // 0x100 [V operator new 0x258211]
