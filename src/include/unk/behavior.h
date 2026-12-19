// AI behaviour base shared by the t1ps4/src/game/ai/behavior TUs (behavior.cpp TU 131,
// behavior-throw.cpp TU 141, behavior-throw-grenade.cpp TU 127, behavior-move-to.cpp
// TU 128, behavior-pick-up.cpp TU 146; BehaviorTree in src/unsorted/tu_0122.cpp).
// NOT an original header.  First author opus55-speech-1; Behavior itself filled in by
// o55-gbeh-1 from behavior.cpp (TU 131).  Others may append.
// Evidence tags: [V] read/written as described, [N] name from image text, [I] inferred.
//
// Behavior (vtable vt_14819f8, 16 slots, 0x38 bytes, type record g_1576b70 "Behavior"
// with no parent and a factory that returns NULL).  Slots +0x10, +0x30, +0x48, +0x60 and
// +0x68 of the base vtable point at empty bodies emitted in TU 122 (0x109110..0x109150):
// header-inline virtuals of the base, emitted once there [I].
#pragma once

#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"   // Process, Clock, Unk_Event, Unk_BoxedValue, sub_0becd80, sub_0bebb70

typedef uint8_t  U8;
typedef uint32_t U32;

struct Unk_Npc;   // the NPC (a Process; see Unk_NpcAsProcess)

// BehaviorAllocator (behavior-allocator.cpp, TU 136).  Same declaration as the class in
// that file (which keeps a file-local copy; proposal: include this header there).
class BehaviorAllocator
{
public:
    enum { kInvalidMarker = 0xfffff };   // [N] 'BehaviorAllocator::kInvalidMarker'; value from
                                         // Behavior::Behavior (0x7ffff8 >> 3) and the assert in 0x10dfa0 [V]
    BehaviorAllocator(U32 capacityBytes);
    void Relocate(intptr_t delta, const void* lo, const void* hi);
    void Open();                      // 0x110df0
    void Close();                     // 0x110e80
    void FreeToMarker(U32 marker);    // 0x110f60

    U8* m_pBuffer;              // +0x00 [V]
    U32 m_capacityBytes;        // +0x08 [V][N]
    U32 m_marker;               // +0x0c [V][N]
    U32 m_highWaterMark : 31;   // +0x10 [V] [I]
    U32 m_isOpen : 1;           //        bit 31 [V][N]
};

// NPC members used by the behaviours (the Npc layout lives with npc.cpp, TU 105). [V]
static inline Process* Unk_NpcAsProcess(Unk_Npc* pNpc) { return (Process*)(void*)pNpc; }
static inline BehaviorAllocator* Unk_NpcBehaviorAllocator(Unk_Npc* pNpc)   // +0xef8 [V]
{
    return *(BehaviorAllocator**)((U8*)pNpc + 0xef8);
}

// Object passed to vf_20 / vf_28 / vf_30; its slot +0xc0 is called with (event, 0) by
// BehaviorTree [V], which is Process::vf_c0 (event dispatch): the NPC as a Process [I].
class Unk_BehaviorRunner
{
public:
    virtual void v00(); virtual void v08(); virtual void v10(); virtual void v18();
    virtual void v20(); virtual void v28(); virtual void v30(); virtual void v38();
    virtual void v40(); virtual void v48(); virtual void v50(); virtual void v58();
    virtual void v60(); virtual void v68(); virtual void v70(); virtual void v78();
    virtual void v80(); virtual void v88(); virtual void v90(); virtual void v98();
    virtual void va0(); virtual void va8(); virtual void vb0(); virtual void vb8();
    virtual void vc0(void* arg, U32 a);   // +0xc0
};

class Behavior
{
public:
    // Status values: names of the table 0x1481a90 ("created", "running", "failed",
    // "complete"); kStatusCreated from the assert text [N], the other enumerator names [I].
    enum Status { kStatusCreated = 0, kStatusRunning = 1, kStatusFailed = 2, kStatusCompleted = 3 };

    Behavior(U32 typeId);                                   // 0x10d9c0
    virtual ~Behavior();                                    // +0x00 0x10dcf0 / +0x08 0x10dd00
    virtual void vf_10() {}                                 // +0x10 0x109110 empty; called on a new child before
                                                            //       the allocator is closed (args UNRESOLVED)
    virtual void vf_18(I64 delta, char* lo, char* hi);      // +0x18 0x10dd10 relocate pointers in [lo, hi)
    virtual void vf_20(Unk_BehaviorRunner* pNpc, void* pEvent);   // +0x20 0x10e3c0 event down: child first, then vf_30
    virtual void vf_28(Unk_BehaviorRunner* pNpc, void* pEvent);   // +0x28 0x10e520 event up: vf_30, then the parent
    virtual void vf_30(Unk_BehaviorRunner* pNpc, void* pEvent) {} // +0x30 0x109120 empty: handle an event
    virtual bool vf_38(Unk_Npc* pNpc, void* pOut);          // +0x38 0x10e290 asks the child, false without one
    virtual void vf_40();                                   // +0x40 0x10e570 empty (args UNRESOLVED)
    virtual void vf_48() {}                                 // +0x48 0x109130 empty (args UNRESOLVED)
    virtual void vf_50(Unk_Npc* pNpc);                      // +0x50 0x10db70 start (base: debug selection test only)
    virtual void vf_58(Unk_Npc* pNpc);                      // +0x58 0x10dc20 stop: stops the child (vf_78)
    virtual void vf_60(Unk_Npc* pNpc) {}                    // +0x60 0x109140 empty: update
    virtual const char* vf_68() { return ""; }             // +0x68 0x109150 name ("")
    virtual void vf_70(Unk_Npc* pNpc);                      // +0x70 0x10da10 vf_50 then m_started
    virtual void vf_78(Unk_Npc* pNpc);                      // +0x78 0x10da30 running -> vf_58, completed

    static void* TypeFactory(void* pParams, void* pMem);    // 0x10d9b0 returns NULL

    void sub_010dae0();                                     // complete (status 3)
    void sub_010dd80(U32 marker);                           // set m_allocMarker
    void sub_010dd90(U32 reason);                           // fail (status 2) with a reason id
    void sub_010de30();                                     // completed -> running again
    const char* sub_010ded0() const;                        // status name
    void sub_010def0(Behavior* pParent);                    // set the parent
    void sub_010df00(Unk_Npc* pNpc);                        // destroy the child, reopen the allocator
    void DestroyChildBehavior(Unk_Npc* pNpc);               // 0x10dfa0 [N assert function name]
    void ChangeChildBehavior(Unk_Npc* pNpc, Behavior* pNewBehavior);              // 0x10e030 [N]
    void ChangeChildBehaviorPreallocated(Unk_Npc* pNpc, Behavior* pNewBehavior);  // 0x10e130 [N]
    void sub_010e200(Unk_Npc* pNpc);                        // update the tree (recursive)
    Unk_ProcessFrames sub_010e580(Unk_Npc* pNpc) const;     // frames since started
    bool sub_010e5a0(Unk_Npc* pNpc, const Unk_ProcessFrames* pFrames) const;   // elapsed >= *pFrames

    U32  m_status : 2;            // +0x08 [V][N 'pNewBehavior->m_status']
    U32  m_started : 1;           //       bit 2 [V] set by vf_70, cleared after vf_58 in 0x10e200 [I name]
    U32  m_allocMarker : 29;      //       bits 3.. [V][N 'm_allocMarker']
    U32  field_0c;                // +0x0c [V] reason id of the last fail, 0 otherwise
    U32  m_typeId;                // +0x10 [V]
    U32  pad_14;
    Unk_TypeRecord* field_18;     // +0x18 [V] sub_0bebb70(&g_1a89ce8, typeId)
    Behavior* field_20;           // +0x20 [V] parent (set by ChangeChildBehavior)
    Behavior* m_pChildBehavior;   // +0x28 [V][N]
    I32  field_30;                // +0x30 [V] NPC clock frame when started; 0x7fffffff before
};   // size 0x38 [V] (type registration); derived members may start in the tail padding at +0x34
     // (BehaviorDrawGrenade's params, [V] 0x10b8c8)

// Response value returned (through a hidden pointer) by the event helpers 0x10e2b0..0x10e490:
// copy-constructed with sub_0becd80 from the event's response.  [I] wrapper type.
struct Unk_BehaviorEventResponse
{
    Unk_BoxedValue m_value;
    explicit Unk_BehaviorEventResponse(const Unk_BoxedValue& v) { sub_0becd80(Unk_AsBoxed(&m_value), Unk_AsBoxed(&v)); }
    Unk_BehaviorEventResponse(const Unk_BehaviorEventResponse& o) { sub_0becd80(Unk_AsBoxed(&m_value), Unk_AsBoxed(&o.m_value)); }
};

// Build an event (msg, no sender, up to four parameters), deliver it and return its response.
Unk_BehaviorEventResponse sub_010e2b0(Behavior* pBehavior, Unk_BehaviorRunner* pNpc, StringId32 msg,
                                      const Unk_BoxedValue* p0, const Unk_BoxedValue* p1,
                                      const Unk_BoxedValue* p2, const Unk_BoxedValue* p3);   // to pBehavior (vf_20)
Unk_BehaviorEventResponse sub_010e330(Behavior* pBehavior, Unk_BehaviorRunner* pNpc, StringId32 msg,
                                      const Unk_BoxedValue* p0, const Unk_BoxedValue* p1,
                                      const Unk_BoxedValue* p2, const Unk_BoxedValue* p3);   // to its child (vf_20)
Unk_BehaviorEventResponse sub_010e410(Behavior* pBehavior, Unk_BehaviorRunner* pNpc, StringId32 msg,
                                      const Unk_BoxedValue* p0, const Unk_BoxedValue* p1,
                                      const Unk_BoxedValue* p2, const Unk_BoxedValue* p3);   // to pBehavior (vf_28)
Unk_BehaviorEventResponse sub_010e490(Behavior* pBehavior, Unk_BehaviorRunner* pNpc, StringId32 msg,
                                      const Unk_BoxedValue* p0, const Unk_BoxedValue* p1,
                                      const Unk_BoxedValue* p2, const Unk_BoxedValue* p3);   // to its parent (vf_28)

extern Unk_TypeRecord g_1576b70;   // type record "Behavior"

// behavior.h inline (assert file '.\\game/ai/behavior/behavior.h' [N]): a behaviour's raw
// parameter block starts with the behaviour's type id.  Moved here from behavior-pick-up.cpp.
#define BEHAVIOR_H_FILE ".\\game/ai/behavior/behavior.h"
// A scalar held in a class with its own assignment [I]: parameter blocks copied member by member copy
// each of these as a single dword, apart from the plain members next to it [V 0x117212, 0x118cd3].
template <typename T>
struct Unk_ScalarClass
{
    T m_value;
    Unk_ScalarClass() {}
    Unk_ScalarClass(T value) : m_value(value) {}
    Unk_ScalarClass& operator=(const Unk_ScalarClass& other) { m_value = other.m_value; return *this; }
    operator T() const { return m_value; }
};
typedef Unk_ScalarClass<U32> Unk_BehaviorId;   // a string id
// A process handle whose assignment copies the id first [V 0x10f402, 0x116e80].
struct Unk_BehaviorHandle
{
    Unk_ProcessHandleRec* m_pRec;   // +0x00
    U32                   m_id;     // +0x08
    Unk_BehaviorHandle& operator=(const Unk_BehaviorHandle& other)
    {
        m_id = other.m_id;
        m_pRec = other.m_pRec;
        return *this;
    }
};
// Returns NULL after the first assert when there is no block: callers that read the result anyway end
// in a trap there [V 0x10b01a], the others test it [V 0x117234, 0x12c266].
template <typename T>
static inline const T* BehaviorPunRequired(const void* pRawParams, U32 typeId)
{
    RECON_ASSERT(pRawParams, "pRawParams", BEHAVIOR_H_FILE, "BehaviorPunRequired", 0x32);
    if (!pRawParams)
        return NULL;
    const T* pParams = (const T*)pRawParams;
    RECON_ASSERT(pParams->m_typeId == typeId, "pParams->m_typeId == typeId", BEHAVIOR_H_FILE, "BehaviorPunRequired", 0x36);
    return pParams;
}

// Virtual call through a slot offset on an object whose class is not declared.
template <typename Fn>
static inline Fn Unk_VirtualSlot(const void* p, size_t offset)
{
    return (*(Fn* const*)p)[offset / sizeof(void*)];
}

// The NPC as the Character that unk/game-ai.h declares the npc.cpp functions on.
class Character;
static inline Character* Unk_NpcAsCharacter(Unk_Npc* pNpc) { return (Character*)(void*)pNpc; }

// ---------------------------------------------------------------------------
// Appended by o55-gbeh-2 for behavior-interact-env-utils.cpp (TU 151), behavior-check-dead.cpp
// (TU 156) and behavior-give.cpp (TU 145).
//
// BehaviorFsm (type-system.md: not registered in this image; its subclasses register with the
// parent "Behavior").  Vtable 0x1481290 (18 slots); every slot it adds is an inline virtual
// emitted in TU 123 (0x109780..0x109910), so the class lives in a header [I].  Layout from the
// constructors inlined into BehaviorGive (0x117140) and BehaviorInteractWithEnvMove (0x126a30).
// ---------------------------------------------------------------------------
#include "unk/ndlib-util.h"   // Unk_Fsm_14f2948, Unk_FsmStateDesc
#include "unk/simd-vec.h"     // Unk_Vec4

// The state machine member (vtable 0x1481330: inline destructor 0x109900 / 0x109910 in TU 123,
// slot +0x10 the base relocate 0xc028a0).  No members of its own [V].  Both destructors here are
// inline: subclass destructors such as 0x11ddb0 call the Fsm base 0xc026a0 directly.
class Unk_BehaviorFsmMachine : public Unk_Fsm_14f2948
{
public:
    Unk_BehaviorFsmMachine() {}
    virtual ~Unk_BehaviorFsmMachine() {}
};

class BehaviorFsm : public Behavior
{
public:
    BehaviorFsm(U32 typeId) : Behavior(typeId), m_pNpc(NULL) {}
    virtual ~BehaviorFsm() {}                              // 0x109890 / 0x1098c0 (TU 123)
    virtual void vf_10();                                   // +0x10 0x109780 m_fsm.InitRaw(this, max(vf_80(), 0x20), 0)
    virtual void vf_18(I64 delta, char* lo, char* hi);      // +0x18 0x1097c0 relocate m_fsm and m_pNpc
    virtual void vf_40();                                   // +0x40 0x109820 empty
    virtual void vf_70(Unk_Npc* pNpc);                      // +0x70 0x109830 m_pNpc = pNpc, then vf_50
    virtual void vf_78(Unk_Npc* pNpc);                      // +0x78 0x109840 vf_58, then destroy the state
    virtual U32  vf_80();                                   // +0x80 0x109870 returns 0x20 (state size) [I]
    virtual void vf_88();                                   // +0x88 0x109880 empty

    Unk_BehaviorFsmMachine m_fsm;   // +0x38 [V] (0x60 bytes)
    Unk_Npc*               m_pNpc;  // +0x98 [V] set by vf_70
};   // 0xa0 [V] (subclass parameters start at +0xa0, BehaviorCornerCheck 0x1263fa)

// State base of the behaviour machines (finite-state-machine.h: assert file
// '../../shared/src\\ndlib/util/finite-state-machine.h', function 'LatchStartTime', 'pSelf',
// 'pClock').  Vtable 7 slots: dtor, D0, +0x10 relocate (0xea2d0, TU 114), +0x18 enter,
// +0x20 exit, +0x28 LatchStartTime (0x109a60, TU 123), +0x30 update.  Created by a
// "$StateFactory" with operator new (the machine pushes its buffer allocator).
class Unk_BehaviorFsmState
{
public:
    Unk_BehaviorFsmState(const Unk_FsmStateDesc* pDesc) : m_pDesc(pDesc), m_startTime(0) {}
    // Some derived constructors store the descriptor after their vptr [V 0x122868].
    Unk_BehaviorFsmState() : m_startTime(0) {}
    virtual ~Unk_BehaviorFsmState() {}
    virtual void vf_10(intptr_t delta, uintptr_t lo, uintptr_t hi);   // 0xea2d0 relocate m_pSelf
    virtual void OnEnter() = 0;                                       // +0x18 [I name]
    virtual void OnExit();                                            // +0x20 [I name]; default 0x10a7f0 (TU 124, empty)
    virtual void LatchStartTime();                                    // +0x28 0x109a60 [N]
    virtual bool vf_30() = 0;                                         // +0x30 update [I]

    BehaviorFsm*            m_pSelf;      // +0x08 [V][N 'pSelf'] set by the machine
    const Unk_FsmStateDesc* m_pDesc;      // +0x10 [V]
    I32                     m_startTime;  // +0x18 [V] npc clock frame (LatchStartTime)
};

// FSM state record constructor (TU 114): {factory, name, SID(name), priority}.  Same body
// as close-in-skill.cpp's local Unk_SkillStateDesc constructor.
typedef Unk_BehaviorFsmState* (*Unk_BehaviorStateFactoryFn)(const Unk_FsmStateDesc* pDesc, void* pMem);
void sub_00e9700(Unk_FsmStateDesc* pDesc, Unk_BehaviorStateFactoryFn factory, const char* name, I32 priority);

// BehaviorCornerCheck (behavior-interact-env-move.cpp, TU 154; type id 0x42d0857, vtable
// 0x1483298, 0x1d0 bytes).
class BehaviorCornerCheck;
bool sub_0126600(const BehaviorCornerCheck* pBehavior);   // 0x126600 running and in state g_1512c08 [V]

// BehaviorInteractWithEnvMove (TU 154 constructor 0x126a30; type id 0xab5d9505, vtable
// 0x1483338, 0x180 bytes).  Slots +0x30 (0x11e730) and +0x48 (0x121fe0) and several helpers
// are defined in behavior-interact-env-utils.cpp (TU 151).  Only members touched in TU 151
// and by the constructor are declared.
struct Unk_PathWaypoints;   // unk/nav.h
class Unk_ActionPack;       // unk/nav.h
// TU 151 0x11f3c0: position and facing of an action pack (pOut[0], pOut[1]); caller 0x1275a0.
void sub_011f3c0(const Unk_ActionPack* pAp, Unk_Vec4* pOut);
class BehaviorInteractWithEnvMove : public BehaviorFsm
{
public:
    virtual ~BehaviorInteractWithEnvMove();                          // 0x126fe0 / 0x127030
    virtual void vf_30(Unk_BehaviorRunner* pNpc, void* pEvent);      // +0x30 0x11e730
    virtual void vf_48();                                            // +0x48 0x121fe0 empty
    virtual void vf_50(Unk_Npc* pNpc);                               // +0x50 0x126cb0
    virtual void vf_58(Unk_Npc* pNpc);                               // +0x58 0x126dd0
    virtual void vf_60(Unk_Npc* pNpc);                               // +0x60 0x126bf0

    bool sub_011e170();                                              // child is a running corner check
    bool sub_011e2c0(Unk_Vec4* pOutDir);                             // player is approaching
    void sub_011e840(const Unk_PathWaypoints* pPath);                // take a new path
    void sub_011f330(Unk_Npc* pNpc, const Unk_ActionPack* pAp);   // rdi unused
    void sub_011f410(Unk_Npc* pNpc, const Unk_Vec4* pPosDir);       // rdi unused; no callers [I class]
    void sub_011f460();
    bool sub_011f670(const Unk_Vec4* pA, const Unk_Vec4* pB) const;  // rdi unused
    // Added by o55-gbeh-6 for behavior-search.cpp (TU 144): the parameter block (defined in
    // unk/behavior-params.h, it holds a Unk_LookAimStorage), the constructor, and 0x11f6d0 (TU 151,
    // checks the active child and proximity to the path goal). [V abi]
    struct Params;
    BehaviorInteractWithEnvMove(const void* pRawParams);            // 0x126a30
    bool sub_011f6d0(Unk_Npc* pNpc, float f);                        // 0x11f6d0
    // Added by o55-gbeh-7 (behavior-interact-env-move.cpp, TU 154): the type factory, the
    // states (defined in that file; names from the state records) and their switches.
    class CornerCheckMove;
    class IdlePerformance;
    class FindNextInteractable;
    static void* TypeFactory(void* pParams, void* pMem);            // 0x1269f0
    bool GoFindNextInteractable();                                   // 0x126db0
    bool GoCornerCheckMove();                                        // 0x126e80
    bool GoIdlePerformance();                                        // 0x126ee0

    U32      m_paramsTypeId;   // +0xa0 [V]
    U8       pad_a4[0x0c];
    Unk_Vec4 field_b0;         // +0xb0 [V] params
    U32      field_c0;         // +0xc0 [V] params
    U8       pad_c4[0x0c];
    U8       field_d0[0x40];   // +0xd0 [V] constructed by sub_01ab570
    U8       field_110;        // +0x110 [V]
    U8       field_111;        // +0x111 [V] bit 1 tested by vf_60
    U8       pad_112[0x0e];
    U8*      field_120;        // +0x120 [V] object whose +0x180 sub_011f460 clears [I]
                               //   (Unk_EnvMoveCandidates, freed by vf_58 0x126dd0 [V])
    void*    field_128;        // +0x128 [V] freed by vf_58; passed to sub_011fbb0 (o55-gbeh-7)
    U32      field_130;        // +0x130 [V] action pack handle (sub_0898520)
    U8       pad_134[0x0c];
    Unk_Vec4 field_140;        // +0x140 [V] position from event 0xb1afc8fc
    Unk_Vec4 field_150;        // +0x150 [V] rotation from event 0xb1afc8fc
    U32      field_160;        // +0x160 [V] npc clock frame of that event
    I32      field_164;        // +0x164 [V] IdlePerformance end frame (0x127ad0) (o55-gbeh-7; was pad_164)
    // o55-gbeh-7: bits 0..5 split from one 6-bit field (TU 154 sets them one by one).
    U16      field_168_0 : 1;  // +0x168 [V] cleared by the constructor (9 bits); bit 0 set by vf_50,
                               //   cleared by CornerCheckMove's enter
    U16      field_168_1 : 1;  //   bit 1 [V] result of sub_011fbb0 (0x128030)
    U16      field_168_2 : 1;  //   bit 2 [V] cleared by vf_50 only
    U16      field_168_3 : 1;  //   bit 3 [V] in IdlePerformance
    U16      field_168_4 : 1;  //   bit 4 [V] params bit 0 (+0x111) latched for the corner check
    U16      field_168_5 : 1;  //   bit 5 [V] in CornerCheckMove
    U16      field_168_6 : 1;  //   bit 6: accept new paths (sub_011e840); in FindNextInteractable
    U16      field_168_7 : 1;  //   bit 7: a locator arrived, check the next path against it
    U16      field_168_8 : 1;  //   bit 8: path reversed (set with field_174 = 1)
    U16      pad_168_9 : 7;
    U8       pad_16a[2];
    float    field_16c;        // +0x16c [V] FindNextInteractable timer (0.4 s) (o55-gbeh-7: added; without it
                               //   field_170 / field_174 sat at +0x16c / +0x170)
    float    field_170;        // +0x170 [V] vf_60 timer
    float    field_174;        // +0x174 [V] -1 constructed; 1 when the path turns back
    U8       pad_178[8];
};   // 0x180 [V]

// BehaviorFollow (TU 159, no path; type id 0x51a93e62, vtable 0x1483b20, 0x70 bytes).  Created by
// BehaviorGive::Follow (behavior-give.cpp).  Only the constructors are declared. [V]
class BehaviorFollow : public Behavior
{
public:
    struct Params
    {
        U32 m_typeId;          // +0x00 [V] 0x51a93e62
        U8  field_04 : 3;      // +0x04 bits 0..2 cleared [V]
        U8  pad_04 : 5;
        U8  pad_05[3];         // size 8: the ctor 0x12c1e0 copies +0 and +4 only; 0x25ed40 clears one qword [V]
        Params();              // 0x12c1d0
    };
    BehaviorFollow(const void* pRawParams);   // 0x12c1e0
    virtual ~BehaviorFollow();
    static void* TypeFactory(void*,void*);
    void vf_30(Unk_BehaviorRunner*,void*) override;
    void vf_50(Unk_Npc*) override;
    void vf_58(Unk_Npc*) override;
    void vf_60(Unk_Npc*) override;
    void sub_012c2a0(Unk_Npc*,struct Unk_FollowSettings*);

    U8 field_38[0x38];   // +0x38 UNRESOLVED (members of TU 159); size 0x70 [V new 0x70 at 0x118312]
};

// ---------------------------------------------------------------------------
// Appended by o55-gbeh-3 for behavior-avoid.cpp (TU 153).
// ---------------------------------------------------------------------------

// behavior.h inline (assert 'pParams->m_typeId == typeId', function 'BehaviorPunOptional', line
// 0x29 [N]): like BehaviorPunRequired, but a NULL parameter block is allowed (no assert).  [V 0x125953]
template <typename T>
static inline const T* BehaviorPunOptional(const void* pRawParams, U32 typeId)
{
    if (!pRawParams)
        return NULL;
    const T* pParams = (const T*)pRawParams;
    RECON_ASSERT(pParams->m_typeId == typeId, "pParams->m_typeId == typeId", BEHAVIOR_H_FILE, "BehaviorPunOptional", 0x29);
    return pParams;
}

// BehaviorMoveTo (behavior-move-to.cpp TU 128): unk/behavior-params.h (its parameters hold a
// Unk_LookAimStorage from unk/game-ai.h, which this header cannot include).

// BehaviorTurnToFace (TU 138, no path; type id 0xa3d17d9f, vtable 0x1481f40, 0x70 bytes).
class alignas(16) BehaviorTurnToFace : public Behavior
{
public:
    struct Params   // 0x30 bytes [I: stack slot in 0x125ce0]
    {
        Params();                // 0x111500
        Unk_BehaviorId m_typeId;   // +0x00 [V] 0xa3d17d9f
        U32      field_04;       // +0x04 [V] 0
        Unk_Vec4 field_10;       // +0x10 [V] 0
        I32      field_20;       // +0x20 [V] 1
    };
    BehaviorTurnToFace(const void* pRawParams);   // 0x1115e0
    virtual ~BehaviorTurnToFace();
    static void* TypeFactory(void*,void*);
    void vf_50(Unk_Npc*) override;     // 0x111690
    void vf_58(Unk_Npc*) override;     // 0x111890
    void vf_60(Unk_Npc*) override;     // 0x1118e0

    U8 data_38[0x38];    // +0x38 (+0x40 copy of the parameters [V]); size 0x70
};

// ---------------------------------------------------------------------------
// Appended by o55-gbeh-7 for behavior-interact-env-move.cpp (TU 154).
// ---------------------------------------------------------------------------
// Interactable candidates of BehaviorInteractWithEnvMove (0x184 bytes [I]): a local in 0x128030
// or the object at +0x120.  An entry's constructor stores -1 (no action pack) at +0x00 and zero at
// +0x10; +0x20 is not written [V 0x12805f..0x1280e6].  Filled by sub_011fbb0 (TU 151).
struct Unk_EnvMoveCandidate
{
    U32      m_hAp;      // +0x00 [V] action pack handle (sub_0898540 of entry 0 in 0x128170)
    U32      pad_04[3];
    Unk_Vec4 field_10;   // +0x10 [V] zero
    Unk_Vec4 field_20;   // +0x20 never written here
    Unk_EnvMoveCandidate() : m_hAp(0xffffffff), field_10(_mm_setzero_ps()) {}
};
struct Unk_EnvMoveCandidates
{
    Unk_EnvMoveCandidate m_entries[8];   // +0x000 [V] (maximum 8 passed to sub_011fbb0)
    I32                  m_count;        // +0x180 [V] 0; > 0 tested (signed); cleared by sub_011f460 [V]
    Unk_EnvMoveCandidates() : m_count(0) {}
};
// behavior-interact-env-utils.cpp (TU 151), 0x11fbb0 (7148 bytes): searches the
// path for interactables into pOut (count *pCount, at most maxCount).  p5 records rejected packs, a6 bypasses search history.
// TU 154 passes +0x128, 0, 0. [V abi: 6 register arguments, one stack eightbyte read]
bool sub_011fbb0(Unk_Npc* pNpc, const Unk_PathWaypoints* pPath, Unk_EnvMoveCandidates* pOut, I32* pCount,
                 I32 maxCount, void* p5, I32 a6, I32 a7);

// ---------------------------------------------------------------------------
// Appended by o55-gbeh-8 for behavior-melee-approach.cpp (TU 148); the AI skills 0x2418c0, 0x25b900,
// 0x26c050 and 0x2751c0 call CreateMeleeAdvanceBehavior.
// ---------------------------------------------------------------------------
struct Unk_MeleeAdvanceSettings;   // record at config +0x00 (fields in behavior-melee-approach.cpp)
// The 'pConfig' of CreateMeleeAdvanceBehavior [N member names m_frenzy, m_bloaterCharge from its
// assert]; type name [I].  The behaviours copy 0x1a bytes (the data size: the user-provided
// constructor makes it non-POD) [V 0x119e84]; the constructor clears the fields [V 0x119ed9].
struct Unk_MeleeAdvanceConfig
{
    Unk_MeleeAdvanceConfig() : m_pSettings(NULL), m_frenzy(false), m_bloaterCharge(false)
    {
        m_hTarget.m_pRec = NULL;
        m_hTarget.m_id = 0;
    }
    const Unk_MeleeAdvanceSettings* m_pSettings;   // +0x00 [V]
    Unk_ProcessHandle               m_hTarget;     // +0x08 [V] the process to attack
    bool                            m_frenzy;      // +0x18 [V][N]
    bool                            m_bloaterCharge;   // +0x19 [V][N]
};
Behavior* CreateMeleeAdvanceBehavior(const Unk_MeleeAdvanceConfig* pConfig);   // 0x11bd50 [N]

// ---------------------------------------------------------------------------
// Appended by opus-night for ai/skill/follow-skill.cpp (TU 277).
// BehaviorGive (behavior-give.cpp TU 145; type id 0x158cbc6b, 0xd8 bytes) is declared file-locally
// in behavior-give.cpp.  FollowSkill keeps a parameter block at +0x80 and starts the behaviour from
// it [V 0x24ce95, 0x24df74].  These two views repeat what it uses: the parameter block (the layout of
// BehaviorGive::Params there; constructor 0x1170e0) and the constructor 0x117140.  Proposal: move
// BehaviorGive's class declaration here and replace both views with it.
// ---------------------------------------------------------------------------
struct Unk_GiveParams   // 0x18 bytes
{
    U32 m_typeId;       // +0x00 [V] 0x158cbc6b
    U32 field_04;       // +0x04 [V]
    U32 field_08;       // +0x08 [V]
    U32 field_0c;       // +0x0c [V]
    U8  field_10 : 1;   // +0x10 bit 0 [V]
    U8  pad_10 : 7;
    U8  pad_11[7];
    Unk_GiveParams();   // 0x1170e0 (BehaviorGive::Params::Params)
};
class Unk_GiveBehavior : public Behavior
{
public:
    Unk_GiveBehavior(const void* pRawParams);   // 0x117140 (BehaviorGive::BehaviorGive)
    U8 field_38[0xa0];                          // +0x38 members of BehaviorGive (behavior-give.cpp); 0xd8 [V new 0xd8]
};
