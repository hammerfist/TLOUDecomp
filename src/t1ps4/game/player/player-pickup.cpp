// t1ps4/src/game/player/player-pickup.cpp (TU 460, 0x4486e0..0x4497b5, 12 functions; 10
// reconstructed).  Reconstruction by o55-gply-4.  Path from the assert __FILE__ string in
// InstantPickup.
//
// The player's pickup controller (placeholder Unk_14b54b0, named after its vtable; 0x240 bytes,
// allocated by the factory 0x4486e0, called from player.cpp 0x49d6b0).  It derives from the
// move action controller of gamelib/player/moveactioncontroller.cpp (TU 829; constructor
// 0x7f4ad0, vtable 0x14e3a80, AllocatorHeap at +0x10, owner at +0x118), whose class is
// file-local there: this file keeps its own view of it, like player-face.cpp and
// player-hands.cpp (proposal: move MoveActionController into unk/gamelib-player.h).
//
// The controller queues up to 16 pickup processes (handles at +0x130, count at +0x230), picks
// an animation id (+0x234) for the first one from the pickup's height (sub_04b3490: below 0.6,
// up to 1.4, above 0.7 [V constants 0x10da448..0x10da450]) and requests a dialog for item pickups.
//
// Vtable 0x14b54c0 (14 slots): D1 0x4488d0, D0 0x4488f0, 0x7f4b10 (base), relocate 0x448920,
// 0x7f4b30 (base), 0x439ac0 (empty, other TU), 0x448930, 0x448fd0, 0x449010, 0x449050,
// 0x449060, 0x449070, 0x449080, 0x449510 InstantPickup.
//
// Not reconstructed (left for a later batch): 0x449080 (slot 0x60, 1165 bytes: per-frame update
// with an anim-state query, a weapon lookup and a callback object of the player) and 0x449510
// InstantPickup (678 bytes: inlined message-heap allocation 'AllocMessage()', a state-script
// broadcast and the interact control call 0x7ad600).
//
// Names with evidence: none new (InstantPickup was recorded earlier from its assert).
#include <stddef.h>
#include <stdint.h>

#define UNK_HASHTABLE_H_FILE "../../shared/src\\corelib/containers/hashtable.h"

#include "unk/process.h"          // Process, Unk_ProcessFromHandle, sub_0a7f180, sub_0a6f4d0
#include "unk/game-object.h"      // Character
#include "unk/facts.h"            // FactDictionary, FactEntry, sub_0007480
#include "unk/common-audio.h"     // g_1565d90, sub_0016fc0
#include "unk/sfx-process.h"      // g_16207d0
#include "unk/gamelib-script.h"   // sub_0bebb00
#include "unk/game-net.h"         // g_151dbf8 (sub_038d380)
#include "unk/game-interactable.h"   // ItemPickup, sub_02c0810
#include "unk/game-player.h"      // sub_04e6af0, sub_04b3490
#include "../../../shared/corelib/memory/allocator-heap.h"   // AllocatorHeap

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))
#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

// View of MoveActionController (moveactioncontroller.cpp, TU 829): only what this TU uses.  The
// destructor is inline: the derived destructors store the base vtable and destroy the heap
// [V 0x4488d0].
class Unk_PickupCtrlBase
{
public:
    Unk_PickupCtrlBase();                                                 // 0x7f4ad0
    virtual ~Unk_PickupCtrlBase() {}
    virtual void vf_10(void* a1, void* pSequencer);                       // +0x10 0x7f4b10
    virtual void vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi);       // +0x18 0x7f4f90 relocate
    virtual void vf_20();                                                 // +0x20 0x7f4b30
    virtual void vf_28();                                                 // +0x28 0x439ac0

    U64           field_08;
    AllocatorHeap m_heap;      // +0x010
    U64           pad_108;
    I32           field_110;
    U32           pad_114;
    Character*    m_pOwner;    // +0x118 [V] the player
    void*         field_120;
};

// Process handle with a clearing constructor (each of the 16 is stored as {NULL, 0} by the
// factory [V 0x448753..0x448899]).
struct Unk_PickupHandle
{
    Unk_ProcessHandleRec* m_pRec;
    U32                   m_id;
    U32                   pad_0c;

    Unk_PickupHandle() : m_pRec(NULL), m_id(0) {}
    Process* ToProcess() const { return Unk_ProcessFromHandle(m_pRec, m_id); }
};

class Unk_14b54b0 : public Unk_PickupCtrlBase
{
public:
    // The factory zero-fills the base part (0x128 bytes) before the base constructor runs
    // [V 0x4486f3..0x448735]: value-initialisation of a base whose constructor is not
    // user-provided in the original [I].  Written here as value-initialisation of this class
    // (implicit constructor, member initialisers below), which zero-fills all 0x240 bytes; the
    // extra bytes are padding or flags (m_129..m_12b) that are written before being read.
    virtual ~Unk_14b54b0();
    virtual void vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi);
    virtual void vf_30(Process* pPickup);
    virtual bool vf_38();
    virtual bool vf_40();
    virtual bool vf_48();
    virtual bool vf_50();
    virtual bool vf_58();
    virtual void vf_60();                // 0x449080 (not reconstructed)
    virtual void InstantPickup();        // 0x449510 (not reconstructed)

    I32 Frame() const { return m_pOwner->field_b0->m_frame; }

    bool             m_128 = false;  // +0x128 [V] a pickup is in progress [I]
    bool             m_129;          // +0x129 [V] read by vf_38
    bool             m_12a;          // +0x12a [V] read by vf_40
    bool             m_12b;          // +0x12b [V] set by 0x449080
    U32              pad_12c;
    Unk_PickupHandle m_handles[16];  // +0x130 [V] queued pickup processes
    U32              m_count = 0;    // +0x230 [V] (compared unsigned with 15)
    StringId32       m_234;          // +0x234 [V] animation id of the pickup [I]
    bool             m_238 = false;  // +0x238 [V]
    U8               pad_239[3];
    I32              m_23c = (I32)0xc0000000;   // +0x23c [V] frame of the last finished pickup (0xc0000000 initially)
};

// Fact of a dictionary set through map-array Set (same idiom as faction.cpp).
static inline void Unk_SetFactU32(FactDictionary* pDict, StringId32 key, U32 value)
{
    Unk_BoxedValue v;
    *(U32*)&v.m_value = value;
    v.m_type = 3;
    FactEntry entry(key, v);
    sub_0007480(pDict, &entry);
}

// @func 0x004486e0
// Factory (caller 0x49d6b0 in player.cpp).
Unk_14b54b0* sub_04486e0()
{
    return new Unk_14b54b0();
}

// @func 0x004488d0 sym=_ZN11Unk_14b54b0D1Ev
// @func 0x004488f0 sym=_ZN11Unk_14b54b0D0Ev
Unk_14b54b0::~Unk_14b54b0()
{
}

// @func 0x00448920
void Unk_14b54b0::vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    Unk_PickupCtrlBase::vf_18(delta, lo, hi);
}

// @func 0x00448930
// Queues a pickup process (at most 16; a process already queued, or a second one of the
// 0x4e6af0 kind, is ignored) and, when no pickup is in progress, starts one: the animation id
// (+0x234) by the owner's state and the pickup height, and for item pickups (type 0x262e333b) a
// dialog request with the item id (+0x500), the pickup's and the player's user ids.
void Unk_14b54b0::vf_30(Process* pPickup)
{
    if (m_count > 15)
        return;
    bool isSpecial = sub_04e6af0(pPickup);
    if (m_count != 0) {
        if (isSpecial) {
            for (U64 i = 0; i < m_count; i++) {
                if (m_handles[i].ToProcess() == sub_0a6f4d0(pPickup))
                    return;
                if (sub_04e6af0(m_handles[i].ToProcess()))
                    return;
            }
        } else {
            for (U64 i = 0; i < m_count; i++) {
                if (m_handles[i].ToProcess() == sub_0a6f4d0(pPickup))
                    return;
            }
        }
    }
    U32 index = m_count;
    m_count = index + 1;
    m_handles[index].m_pRec = pPickup->m_pHandle;
    m_handles[index].m_id = pPickup->field_8c;
    if (m_128)
        return;

    // One 32-bit store clears m_129..m_12b [V 0x448c06].
    m_128 = true;
    m_129 = false;
    m_12a = false;
    m_12b = false;
    float height = sub_04b3490(pPickup, m_pOwner);
    ItemPickup* pItem = sub_02c0810(pPickup);
    Unk_ProcessHandle hOwner;
    hOwner.m_pRec = NULL;
    hOwner.m_id = 0;
    if (m_pOwner) {
        hOwner.m_pRec = m_pOwner->m_pHandle;
        hOwner.m_id = m_pOwner->field_8c;
    }
    bool hasBuff = g_151dbf8.sub_038d380(0x13f834d0, hOwner, NULL);
    if (pItem != NULL && hasBuff && pItem->field_50e) {
        InstantPickup();
        return;
    }

    if (sub_0a7f180(m_pOwner, 0x1d5fb978)) {
        m_234 = 0xb77bdc03;
    } else if (sub_0a7f180(m_pOwner, 0xb713a9fd)) {
        InstantPickup();
        return;
    } else if (height < 0.6f) {
        m_234 = 0xdae6844f;
        m_129 = true;
    } else if (!(height > 1.4f) && UNK_VCALL(bool, m_pOwner, 0x668)(m_pOwner)) {
        m_234 = height > 0.7f ? 0x917066ca : 0xdae6844f;
        m_129 = true;
    } else {
        m_234 = 0x25da9c21;
        m_12a = true;
    }

    if (!sub_0bebb00(pPickup->field_38, 0x262e333b))
        return;
    if (m_pOwner == NULL)
        return;
    FactEntry entries[16];
    FactDictionary facts;
    facts.m_entries = entries;
    facts.m_capacity = 16;
    facts.m_count = 0;
    Unk_SetFactU32(&facts, 0x1d50437f, UNK_AT(U32, pPickup, 0x500));
    Unk_SetFactU32(&facts, 0xb1df4a73, pPickup->field_a8);
    Unk_SetFactU32(&facts, 0xb01c028e, m_pOwner->field_a8);
    sub_0016fc0(g_1565d90, 0x1e533d42, &facts, &g_16207d0, NULL);
}

// @func 0x00448fd0
// m_129, but false when no pickup is in progress and the last one finished more than 0x4a
// frames ago.
bool Unk_14b54b0::vf_38()
{
    if (!m_128 && Frame() - m_23c > 0x4a)
        return false;
    return m_129;
}

// @func 0x00449010
// As vf_38 with m_12a.
bool Unk_14b54b0::vf_40()
{
    if (!m_128 && Frame() - m_23c > 0x4a)
        return false;
    return m_12a;
}

// @func 0x00449050
bool Unk_14b54b0::vf_48()
{
    return !m_128;
}

// @func 0x00449060
bool Unk_14b54b0::vf_50()
{
    return !m_128;
}

// @func 0x00449070
bool Unk_14b54b0::vf_58()
{
    return !m_128;
}
