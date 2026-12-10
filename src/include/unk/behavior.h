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
    virtual void vf_10();                                   // +0x10 0x109110 empty; called on a new child before
                                                            //       the allocator is closed (args UNRESOLVED)
    virtual void vf_18(I64 delta, char* lo, char* hi);      // +0x18 0x10dd10 relocate pointers in [lo, hi)
    virtual void vf_20(Unk_BehaviorRunner* pNpc, void* pEvent);   // +0x20 0x10e3c0 event down: child first, then vf_30
    virtual void vf_28(Unk_BehaviorRunner* pNpc, void* pEvent);   // +0x28 0x10e520 event up: vf_30, then the parent
    virtual void vf_30(Unk_BehaviorRunner* pNpc, void* pEvent);   // +0x30 0x109120 empty: handle an event
    virtual bool vf_38(Unk_Npc* pNpc, void* pOut);          // +0x38 0x10e290 asks the child, false without one
    virtual void vf_40();                                   // +0x40 0x10e570 empty (args UNRESOLVED)
    virtual void vf_48();                                   // +0x48 0x109130 empty (args UNRESOLVED)
    virtual void vf_50(Unk_Npc* pNpc);                      // +0x50 0x10db70 start (base: debug selection test only)
    virtual void vf_58(Unk_Npc* pNpc);                      // +0x58 0x10dc20 stop: stops the child (vf_78)
    virtual void vf_60(Unk_Npc* pNpc);                      // +0x60 0x109140 empty: update
    virtual const char* vf_68();                            // +0x68 0x109150 name ("")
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
template <typename T>
static inline const T* BehaviorPunRequired(const void* pRawParams, U32 typeId)
{
    RECON_ASSERT(pRawParams, "pRawParams", BEHAVIOR_H_FILE, "BehaviorPunRequired", 0x32);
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
