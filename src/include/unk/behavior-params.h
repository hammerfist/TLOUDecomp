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
// type-system.md; registered with the parent "BehaviorFsm").  First declared by o55-gbeh-3 for
// behavior-search-clear-graph.cpp; completed by o55-gbeh-6 from TU 144 (base BehaviorFsm: the
// constructor installs the machine vtable 0x1481330 at +0x38; full parameter and member layout).
class BehaviorSearch : public BehaviorFsm
{
public:
    // 0xc0 bytes [V: members up to +0xb0, the behaviour's next member at +0x160].  No explicit
    // padding members: the constructor's assignment copies only the fields.
    struct Params
    {
        Params();                        // 0x115500
        U32                m_typeId;     // +0x00 [V] 0xb64f0905
        U8                 field_04_0 : 1;   // +0x04 bit 0 [V] generate the search graph even when sub_0225d30 declines
        U8                 field_04_1 : 1;   //       bit 1 [V] passed to sub_0226070
        U8                 field_04_2 : 1;   //       bit 2 [V] copied to the target parameters (bit 1)
        U8                 field_04_3 : 1;   //       bit 3 [V] regroup target (field_60 / field_70)
        U8                 field_04_4 : 1;   //       bit 4 [V] move with BehaviorInteractWithEnvMove (default 1)
        U8                 field_04_5 : 1;   //       bit 5 [V] skip sub_0225d30; always the plain move
        U8                 field_04_6 : 1;   //       bit 6 [V] traffic-jam check while moving (default 1)
        U8                 field_04_7 : 1;   //       bit 7 [V] no wait/turn in PrepareMove
        I32                field_08;     // +0x08 [V] 0; copied to BehaviorInteractWithEnvMove params +0x20
        Unk_LookAimStorage m_lookAim;    // +0x10 [V] look/aim mode (0x1494ef8 mode by default)
        float              field_50;     // +0x50 [V] 0.04565 (0x3d3afcac) by default; target params +0x0c
        StringId32         field_54;     // +0x54 [V] search region name id
        U32                field_58;     // +0x58 [V] search graph id (0xffffffff by default)
        Unk_Vec4           field_60;     // +0x60 [V] regroup centre (target params m_regroupCenter)
        float              field_70;     // +0x70 [V] regroup radius, -1 by default (m_regroupRadius)
        Unk_SearchPointsRequest field_80;   // +0x80 [V] passed to RequestLockedSearchPoints
    };
    class WaitForToken;      // states, defined in behavior-search.cpp
    class GenerateGraph;
    class PathPlanning;
    class PrepareMove;
    class SearchMove;
    class SolveTrafficJam;

    BehaviorSearch(const void* pRawParams);                 // 0x1155e0 [N]
    virtual ~BehaviorSearch();                              // 0x115ea0 / 0x115ef0
    virtual void vf_50(Unk_Npc* pNpc);                      // +0x50 0x115840 start
    virtual void vf_58(Unk_Npc* pNpc);                      // +0x58 0x115970 stop
    virtual void vf_60(Unk_Npc* pNpc);                      // +0x60 0x115b70 update

    static void* TypeFactory(void* pParams, void* pMem);    // 0x1155a0
    bool GoWaitForToken();                                  // 0x115950
    void sub_0115a50(Unk_Npc* pNpc);                        // 0x115a50 rdi unused
    void sub_0115bb0(Unk_Npc* pNpc);                        // 0x115bb0 rdi unused
    bool sub_0115c50(Unk_Npc* pNpc, float f);               // 0x115c50 (via sub_011f6d0) role UNRESOLVED
    bool GoGenerateGraph();                                 // 0x115d00
    bool GoPathPlanning();                                  // 0x115d60
    bool GoPrepareMove();                                   // 0x115dc0
    bool GoSearchMove();                                    // 0x115e20
    bool GoSolveTrafficJam();                               // 0x115e80

    Params            m_params;           // +0x0a0 [V]
    U8                m_inWaitForToken : 1;    // +0x160 bit 0 [V] set by the state's enter, cleared by its exit [I name]
    U8                m_inPathPlanning : 1;    //        bit 1 [V] [I name]
    U8                m_inPrepareMove : 1;     //        bit 2 [V] [I name]
    U8                m_inSearchMove : 1;      //        bit 3 [V] [I name]
    U8                m_inSolveTrafficJam : 1; //        bit 4 [V] [I name]
    U8                field_160_5 : 1;         //        bit 5 never touched here
    U8                field_160_6 : 1;         //        bit 6 [V] search graph generated (sub_0226070)
    U8                field_160_7 : 1;         //        bit 7 never touched here
    float             field_164;          // +0x164 [V] traffic-jam timer (seconds)
    U32               field_168;          // +0x168 [V] cleared with field_164 on start (one qword store)
    I32               field_16c;          // +0x16c [V] context frame WaitForToken was entered
    I32               field_170;          // +0x170 [V] context frame PrepareMove waits for (0xc0000000: none)
    Unk_ProcessHandle m_hJam;             // +0x178 [V] blocking process for SolveTrafficJam (sub_01db9a0)
    Unk_Vec4          field_190;          // +0x190 [V] NPC position on start (restored to the search knowledge)
    I32               field_1a0;          // +0x1a0 [V] context frame on start
};   // 0x1b0 [V new 0x1b0 at 0x12be7f]

// BehaviorInteractWithEnvMove parameters (behavior-interact-env-move.cpp TU 154; constructor
// 0x126970, inlined into nothing else seen).  0x80 bytes [I: the behaviour copies +0x00..+0x71].
// Appended by o55-gbeh-6 (behavior-search.cpp builds one).
struct BehaviorInteractWithEnvMove::Params
{
    Params();                        // 0x126970
    U32                m_typeId;     // +0x00 [V] 0xab5d9505
    Unk_Vec4           field_10;     // +0x10 [V] 0; target position (parent space)
    I32                field_20;     // +0x20 [V] 0
    alignas(16) Unk_LookAimStorage m_lookAim;   // +0x30 [V] 0x1494ef8 mode by default (alignas [I], as BehaviorAvoid)
    U8                 field_70;     // +0x70 [V] 1
    U8                 field_71_0 : 1;   // +0x71 bit 0 [V] cleared
    U8                 field_71_1 : 1;   //       bit 1 [V] cleared; set by BehaviorSearch::SearchMove
    U8                 pad_71 : 6;
};

// BehaviorSolveTrafficJam (TU 133, no path; type id 0xaaf21323, vtable 0x1481b98, 0x150 bytes;
// a BehaviorFsm by its constructor 0x10f2d0).  Parameters and constructor by o55-gbeh-6,
// states and remaining fields by pending3. [V] offsets, [I] member roles.
class BehaviorSolveTrafficJam : public BehaviorFsm
{
public:
    struct Params   // 0x60 bytes [I]
    {
        Params();                        // 0x10f220
        U32                m_typeId;     // +0x00 [V] 0xaaf21323
        alignas(16) Unk_LookAimStorage m_lookAim;   // +0x10 [V] 0x1494ef8 mode by default (alignas [I])
        Unk_ProcessHandle  m_hObj;       // +0x50 [V] {NULL, 0} by default; the blocking process [I]
    };
    BehaviorSolveTrafficJam(const void* pRawParams);   // 0x10f2d0
    virtual ~BehaviorSolveTrafficJam();

    class Idle;
    class FindAvoidDirection;
    class Move;
    static void* TypeFactory(void*,void*);
    void vf_30(Unk_BehaviorRunner*,void*) override;
    void vf_48() override;
    void vf_50(Unk_Npc*) override;
    void vf_58(Unk_Npc*) override;
    void vf_60(Unk_Npc*) override;
    void sub_010f560();
    void sub_010f7d0(const Unk_PathWaypoints*);
    void sub_010fa20();
    void sub_010fa80();
    Params params;
    U8 flags;                  // +0x100
    bool reversed;
    I32 started,stopped,deadline;
    Unk_Vec4 first,second,origin,goal; // +0x110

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
        Idle(const Unk_FsmStateDesc* pDesc) { m_pDesc = pDesc; }
        virtual ~Idle();
        virtual void OnEnter();
        virtual bool vf_30();
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem);
        BehaviorAvoid* Self() const { return (BehaviorAvoid*)m_pSelf; }
    };

    class Move : public Unk_BehaviorFsmState
    {
    public:
        Move(const Unk_FsmStateDesc* pDesc) { m_pDesc = pDesc; }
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
// type-system.md).  Appended by o55-gai-6 for infected-follow-skill.cpp (TU 287): expanded by pending3
// for TU 123 from the constructor and the three state tables.
class BehaviorInfectedListen : public BehaviorFsm {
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
        bool          field_28;          // +0x28 [V copied] (bool: copied without a compare into BehaviorSurprise's bool at 0x1099d1)
        bool          field_29;          // +0x29 [V] the skill's "point received" bit
    };
    BehaviorInfectedListen(const void* pRawParams);   // 0x109240 [N type record]

    class Listen : public Unk_BehaviorFsmState {
    public:
        Listen(const Unk_FsmStateDesc* pDesc) { m_pDesc = pDesc; }   // descriptor stored after the vptr [V 0x109638]
        ~Listen() override;
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc*,void*);
        void OnEnter() override;
        void OnExit() override;
        bool vf_30() override;

    };
    class Move : public Unk_BehaviorFsmState {
    public:
        Move(const Unk_FsmStateDesc* pDesc) { m_pDesc = pDesc; }     // descriptor stored after the vptr [V 0x109650]
        ~Move() override;
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc*,void*);
        void OnEnter() override;
        void OnExit() override;
        bool vf_30() override;

    };
    class Pause : public Unk_BehaviorFsmState {
    public:
        Pause(const Unk_FsmStateDesc* pDesc) { m_pDesc = pDesc; }    // descriptor stored after the vptr [V 0x1096b0]
        ~Pause() override;
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc*,void*);
        void OnEnter() override;
        void OnExit() override;
        bool vf_30() override;

    };
    static void* TypeFactory(void*,void*);
    ~BehaviorInfectedListen() override;
    void vf_50(Unk_Npc*) override;
    void vf_58(Unk_Npc*) override;
    void vf_60(Unk_Npc*) override;
    void sub_0109570();
    void sub_0109690();
    void sub_01096f0();
    void vf_30(Unk_BehaviorRunner*,void*) override;
    void vf_48() override;
    I32 wait;
    alignas(16) Params params;
    Unk_Vec4 pos;
    U8 flags : 2;
};   // 0x100 [V operator new 0x258211]

// ---------------------------------------------------------------------------
// Appended by o55-gbeh-5 for behavior-scavenge.cpp (TU 152); sub_0261960 (an AI skill) also builds
// the parameters (0x122080) and the behaviour (0x122300).
// BehaviorScavenge: type id 0xfcd4efb1, vtable 0x1482fa8 (18 slots), 0x120 bytes, type record
// "BehaviorScavenge" with the parent "BehaviorFsm"; states "MovingTo", "Using", "ExitCap", "Exit".
// ---------------------------------------------------------------------------
class Unk_ActionPack;   // unk/nav.h

// [N] class name: __FUNCTION__ 'BehaviorScavengeParams' of the assert in the constructor 0x122080.
// 0x60 bytes [V: the behaviour's next member is at +0x100]; alignas(16) [I] gives that size.
struct alignas(16) BehaviorScavengeParams
{
    BehaviorScavengeParams(const Unk_ActionPack* pAp, U32 arg);                         // 0x121ff0
    BehaviorScavengeParams(Unk_Npc* pNpc, const Unk_Vec4& pos, U32 arg, float radius);  // 0x122080 [N]

    U32                m_typeId;    // +0x00 [V] 0xfcd4efb1
    Unk_ApHandle       m_hAp;       // +0x04 [V] the cinematic action pack to use
    StringId32         field_08;    // +0x08 [V] the pack spawner's property 0x3b5e6df3: user id of a
                                    //       process (sub_0a7a3d0) killed by ExitCap; not set without a pack
    U32                field_0c;    // +0x0c [V] constructor argument; Unk_NavMoveParams::m_04 of the move
    Unk_LookAimStorage m_lookAim;   // +0x10 [V] look/aim mode while scavenging
    I32                field_50;    // +0x50 [V] use time in frames; <= 0: the pack's +0xbc (seconds) * 300
};

class BehaviorScavenge : public BehaviorFsm
{
public:
    class MovingTo : public Unk_BehaviorFsmState
    {
    public:
        MovingTo(const Unk_FsmStateDesc* pDesc) { m_pDesc = pDesc; }
        virtual ~MovingTo();
        virtual void OnEnter();     // 0x122a50
        virtual bool vf_30();       // 0x122ab0
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem);
        BehaviorScavenge* Self() const { return (BehaviorScavenge*)m_pSelf; }
    };
    class Using : public Unk_BehaviorFsmState
    {
    public:
        Using(const Unk_FsmStateDesc* pDesc) { m_pDesc = pDesc; }
        virtual ~Using();
        virtual void OnEnter();     // 0x122ba0
        virtual void OnExit();      // 0x122c40
        virtual bool vf_30();       // 0x122cb0
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem);
        BehaviorScavenge* Self() const { return (BehaviorScavenge*)m_pSelf; }
    };
    class ExitCap : public Unk_BehaviorFsmState
    {
    public:
        ExitCap(const Unk_FsmStateDesc* pDesc) { m_pDesc = pDesc; }
        virtual ~ExitCap();
        virtual void OnEnter();     // 0x122e30
        virtual bool vf_30();       // 0x122ed0
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem);
        BehaviorScavenge* Self() const { return (BehaviorScavenge*)m_pSelf; }
    };
    class Exit : public Unk_BehaviorFsmState
    {
    public:
        Exit(const Unk_FsmStateDesc* pDesc) { m_pDesc = pDesc; }
        virtual ~Exit();
        virtual void OnEnter();     // 0x122f30 empty
        virtual bool vf_30();       // 0x122f40
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem);
        BehaviorScavenge* Self() const { return (BehaviorScavenge*)m_pSelf; }
    };

    BehaviorScavenge(const void* pRawParams);                       // 0x122300
    virtual ~BehaviorScavenge();                                    // 0x122980 / 0x1229d0
    virtual void vf_30(Unk_BehaviorRunner* pNpc, void* pEvent);     // +0x30 0x122810
    virtual void vf_48();                                           // +0x48 0x122830 empty
    virtual void vf_50(Unk_Npc* pNpc);                              // +0x50 0x122510 start
    virtual void vf_58(Unk_Npc* pNpc);                              // +0x58 0x122740 stop
    virtual void vf_60(Unk_Npc* pNpc);                              // +0x60 0x1227e0 update
    virtual U32  vf_80();                                           // +0x80 0x122a20 0xa0

    static void* TypeFactory(void* pParams, void* pMem);            // 0x1222c0
    Unk_ActionPack* sub_01226f0();                                  // the parameter pack
    bool sub_0122700();                                             // go to Using
    bool sub_0122720();                                             // go to MovingTo
    bool sub_0122900();                                             // go to ExitCap
    bool sub_0122960();                                             // go to Exit

    BehaviorScavengeParams m_params;     // +0x0a0 [V]
    I32               field_100;         // +0x100 [V] use time in frames (from m_params.field_50 on start)
    U32               pad_104;
    Unk_ProcessHandle m_hObj;            // +0x108 [V] process found by user id field_08 on start
    bool              field_118;         // +0x118 [V] event 0x693a259d: stop (go to ExitCap)
    bool              field_119;         // +0x119 [V] event 0xd6da24a7: stop using
    U8                pad_11a[2];
    U32               field_11c;         // +0x11c [V] npc (+0xf18)->+0x840 saved on start, restored on stop
};   // 0x120 [V]

// ---------------------------------------------------------------------------
// Appended by o55-gbeh-5 for behavior-use-cap.cpp (TU 155); the AI skills sub_0246680, sub_02616b0,
// sub_0269b80 and sub_026e3b0 build the parameters (0x128380) and the behaviour (0x128460).
// BehaviorUseCap: type id 0x4cda7455, vtable 0x1483540 (18 slots), 0x100 bytes, type record
// "BehaviorUseCap" with the parent "BehaviorFsm"; states "WaitingForNotBusy", "WaitingToPlayInPlace",
// "MovingTo", "WaitingForMultiCapSynchronousPlay", "Using", "Exit".
// ---------------------------------------------------------------------------
class BehaviorUseCap : public BehaviorFsm
{
public:
    // 0x50 bytes (the behaviour's next member is at +0xf0) [V].  Class name [I] (no image text).
    struct Params
    {
        Params(const Unk_ActionPack* pAp, U32 arg);                                   // 0x128380
        Params(Unk_Npc* pNpc, const Unk_Vec4* pPos, U32 arg, float radius);           // 0x1283b0

        U32                m_typeId;    // +0x00 [V] 0x4cda7455
        Unk_ApHandle       m_hAp;       // +0x04 [V] the cinematic action pack to use
        U32                field_08;    // +0x08 [V] constructor argument; Unk_NavMoveParams::m_04 of the move
        U32                pad_0c;
        Unk_LookAimStorage m_lookAim;   // +0x10 [V] look/aim mode while using the pack
    };

    class WaitingForNotBusy : public Unk_BehaviorFsmState
    {
    public:
        WaitingForNotBusy(const Unk_FsmStateDesc* pDesc) { m_pDesc = pDesc; }
        virtual ~WaitingForNotBusy();
        virtual void OnEnter();     // 0x128e00 empty
        virtual bool vf_30();       // 0x128e10
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem);
        BehaviorUseCap* Self() const { return (BehaviorUseCap*)m_pSelf; }
    };
    class WaitingToPlayInPlace : public Unk_BehaviorFsmState
    {
    public:
        WaitingToPlayInPlace(const Unk_FsmStateDesc* pDesc) { m_pDesc = pDesc; }
        virtual ~WaitingToPlayInPlace();
        virtual void OnEnter();     // 0x128e90 empty
        virtual bool vf_30();       // 0x128ea0
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem);
        BehaviorUseCap* Self() const { return (BehaviorUseCap*)m_pSelf; }
    };
    class MovingTo : public Unk_BehaviorFsmState
    {
    public:
        MovingTo(const Unk_FsmStateDesc* pDesc) : field_1c(0) { m_pDesc = pDesc; }
        virtual ~MovingTo();
        virtual void OnEnter();     // 0x128f70
        virtual bool vf_30();       // 0x128f90
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem);
        BehaviorUseCap* Self() const { return (BehaviorUseCap*)m_pSelf; }

        I32 field_1c;               // +0x1c [V] npc clock frame on enter (not read in TU 155)
    };
    class WaitingForMultiCapSynchronousPlay : public Unk_BehaviorFsmState
    {
    public:
        WaitingForMultiCapSynchronousPlay(const Unk_FsmStateDesc* pDesc) { m_pDesc = pDesc; }
        virtual ~WaitingForMultiCapSynchronousPlay();
        virtual void OnEnter();     // 0x1290a0
        virtual void OnExit();      // 0x129100
        virtual bool vf_30();       // 0x129120
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem);
        BehaviorUseCap* Self() const { return (BehaviorUseCap*)m_pSelf; }
    };
    class Using : public Unk_BehaviorFsmState
    {
    public:
        Using(const Unk_FsmStateDesc* pDesc) { m_pDesc = pDesc; }
        virtual ~Using();
        virtual void OnEnter();     // 0x1291e0 empty
        virtual void OnExit();      // 0x1291f0
        virtual bool vf_30();       // 0x129260 [N assert function 'Eval']
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem);
        BehaviorUseCap* Self() const { return (BehaviorUseCap*)m_pSelf; }
    };
    class Exit : public Unk_BehaviorFsmState
    {
    public:
        Exit(const Unk_FsmStateDesc* pDesc) { m_pDesc = pDesc; }
        virtual ~Exit();
        virtual void OnEnter();     // 0x129420 empty
        virtual bool vf_30();       // 0x129430
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem);
        BehaviorUseCap* Self() const { return (BehaviorUseCap*)m_pSelf; }
    };

    BehaviorUseCap(const void* pRawParams);                         // 0x128460
    virtual ~BehaviorUseCap();                                      // 0x128d30 / 0x128d80
    virtual void vf_30(Unk_BehaviorRunner* pNpc, void* pEvent);     // +0x30 0x128b30
    virtual void vf_48();                                           // +0x48 0x128b60 empty
    virtual void vf_50(Unk_Npc* pNpc);                              // +0x50 0x128680 start
    virtual void vf_58(Unk_Npc* pNpc);                              // +0x58 0x128a10 stop
    virtual void vf_60(Unk_Npc* pNpc);                              // +0x60 0x128ad0 update
    virtual U32  vf_80();                                           // +0x80 0x128dd0 0xa0

    static void* TypeFactory(void* pParams, void* pMem);            // 0x128420
    Unk_ActionPack* sub_01288d0();                                  // the parameter pack
    bool sub_01288e0();                                             // go to WaitingForNotBusy
    void sub_0128900(Unk_Npc* pNpc);                                // start playing (Using)
    bool sub_01289d0();                                             // go to MovingTo
    bool sub_01289f0();                                             // go to WaitingToPlayInPlace
    bool sub_0128b40();                                             // go to Using
    bool sub_0128c70();                                             // go to WaitingForMultiCapSynchronousPlay
    bool sub_0128d10();                                             // go to Exit

    Params m_params;    // +0x0a0 [V]
    I32    field_f0;    // +0x0f0 [V] use time in frames: the pack's +0xbc (seconds) * 300
    U8     field_f4;    // +0x0f4 [V] event 0x693a259d: stop (tested with != 0, so not a bool [I])
    U8     pad_f5[3];
    U32    field_f8;    // +0x0f8 [V] npc (+0xf18)->+0x840 saved on start, restored on stop
    U32    pad_fc;
};   // 0x100 [V]

// Appended by o55-gai-15 for flank-skill.cpp (TU 276).  BehaviorCover (behavior-cover.cpp TU 143,
// type id 0xde451acd, vtable 0x1482210, 0xf0 bytes). Extended by pending3 from the
// BehaviorFsm registration, constructors and state methods. [V 0x112dc0, 0x112fd0]
class BehaviorCover : public BehaviorFsm
{
public:
    struct Params   // 9 bytes [V 0x112dc0]
    {
        Params();             // 0x112dc0: typeId 0xde451acd, field_04..07 = 1, 1, 0, 1, field_08 = 0
        U32 m_typeId;         // +0x00 [V]
        U8  field_04[4];      // +0x04 [V] stored as one dword 0x01000101
        U8  field_08;         // +0x08 [V]
    };
    BehaviorCover(const void* pRawParams);   // 0x112fd0
    class Idle;
    class Hide;
    class BlindFire;
    class Aim;
    class Reload;
    class PickUp;
    class Share;
    ~BehaviorCover() override;
    static void* TypeFactory(void*,void*);
    void vf_30(Unk_BehaviorRunner*,void*) override;
    void vf_48() override;
    void vf_50(Unk_Npc*) override;
    void vf_58(Unk_Npc*) override;
    void vf_60(Unk_Npc*) override;
    U32 vf_80() override;
    virtual void vf_90();
    virtual void vf_98();
    bool ShouldHide(Unk_Npc*);
    bool SetCoverMode(Unk_Npc*,I32,bool);
    void sub_01132d0();
    void sub_0113550();
    void sub_0113570();
    void sub_0113590();
    bool sub_01139d0(Unk_Npc*);
    bool sub_01139f0(Unk_Npc*);
    void sub_0113a10(Unk_Npc*);
    bool sub_0113a60(Unk_Npc*);
    bool sub_0113a80();
    void sub_0113aa0(Unk_Npc*);
    bool sub_0113af0(Unk_Npc*);
    bool sub_0113b70(Unk_Npc*);
    bool sub_0113bb0(Unk_Npc*);
    bool sub_0113bd0(Unk_Npc*);
    void sub_0113c60();
    bool sub_0113c80(Unk_Npc*);
    void sub_0114190();
    void sub_0114280();

    Params params;                  // +0xa0
    I32 timerA, timerB, field_b4;
    I32 start, nextShare;           // +0xb8
    I32 field_c0, field_c4;
    Unk_Vec4 point;                 // +0xd0
    bool stop, forced;              // +0xe0
};
