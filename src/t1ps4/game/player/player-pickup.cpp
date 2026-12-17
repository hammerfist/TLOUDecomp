// t1ps4/src/game/player/player-pickup.cpp (TU 460, 0x4486e0..0x4497b5, 12 functions; 12
// reconstructed).  Reconstruction by o55-gply-4.  Path from the assert __FILE__ string in
// InstantPickup.
//
// The player's pickup controller (placeholder Unk_14b54b0, named after its vtable; 0x240 bytes,
// allocated by the factory 0x4486e0, called from player.cpp 0x49d6b0).  It derives from the
// move action controller of gamelib/player/moveactioncontroller.cpp (TU 829; constructor
// 0x7f4ad0, vtable 0x14e3a80, AllocatorHeap at +0x10, owner at +0x118), whose class is
// declared in unk/gamelib-player.h (MoveActionController; moved there by o55-gmac-1).
//
// The controller queues up to 16 pickup processes (handles at +0x130, count at +0x230), picks
// an animation id (+0x234) for the first one from the pickup's height (sub_04b3490: below 0.6,
// up to 1.4, above 0.7 [V constants 0x10da448..0x10da450]) and requests a dialog for item pickups.
//
// Vtable 0x14b54c0 (14 slots): D1 0x4488d0, D0 0x4488f0, 0x7f4b10 (base), relocate 0x448920,
// 0x7f4b30 (base), 0x439ac0 (empty, other TU), 0x448930, 0x448fd0, 0x449010, 0x449050,
// 0x449060, 0x449070, 0x449080, 0x449510 InstantPickup.
//
// Update and InstantPickup reconstructed by playerlead. The callback payload
// and player component slots have provisional field names.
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
#include "unk/gamelib-player.h"   // MoveActionController (moveactioncontroller.cpp, TU 829)

#include "unk/player-pickup-update.h"

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))
#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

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

class Unk_14b54b0 : public MoveActionController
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
    virtual void vf_60();                // 0x449080
    virtual void InstantPickup();        // 0x449510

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
    MoveActionController::vf_18(delta, lo, hi);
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
    if (m_128 || Frame() - m_23c <= 0x4a)
        return m_129;
    return false;
}

// @func 0x00449010
// As vf_38 with m_12a.
bool Unk_14b54b0::vf_40()
{
    if (m_128 || Frame() - m_23c <= 0x4a)
        return m_12a;
    return false;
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

// @func 0x00449080
void Unk_14b54b0::vf_60()
{
    if (!m_count) {
        m_128 = false;
        return;
    }
    const U8* data = sub_09e2d30(sub_09fbd50(sub_09fad80(sub_07dcc00(m_pOwner))));
    if (!m_128)
        return;

    if (!m_12b) {
        bool flag = data[0x74] != 0;
        bool first = vf_38();
        bool attempt = flag && !first;
        if (!attempt) {
            bool second = vf_40();
            attempt = (!flag && second) || (!vf_40() && !vf_38());
        }
        if (attempt) {
            Unk_PickupHandle h = m_handles[0];
            bool special = false;
            if (h.ToProcess()) {
                auto* target = h.ToProcess();
                if (sub_0bebb00(target->field_38, 0x262e333b) && !g_15dee08[0x32]) {
                    sub_06be9d0(UNK_AT(U32, h.ToProcess(), 0x500));
                    special = true;
                }
            }
            if (special) m_238 = true;
            else {
                void* controller = UNK_AT(void*, m_pOwner, 0x1088);
                if (UNK_VCALL(I32, controller, 0x90)(controller) == -1)
                    m_238 = !m_238;
                else {
                    controller = UNK_AT(void*, m_pOwner, 0x1088);
                    m_238 = UNK_VCALL(I32, controller, 0x2a0)(controller) == 0;
                }
            }
            if (m_234 == 0xb77bdc03) {
                void* controller = UNK_AT(void*, m_pOwner, 0x1150);
                m_238 = UNK_VCALL(bool, controller, 0x90)(controller);
            }
            alignas(16) U8 params[0x40];
            UNK_AT(U64, params, 0) = 0;
            UNK_AT(U32, params, 0xc) = 0;
            UNK_AT(U32, params, 0x18) = 12;
            params[0x1c] = m_238;
            params[0x1d] = 0;
            UNK_AT(Unk_Vec4, params, 0x20) = _mm_setr_ps(-1, 0, -1, -1);
            UNK_AT(float, params, 0x30) = -1;
            UNK_AT(U64, params, 0x38) = 0;
            if (h.ToProcess()) {
                void* callback = UNK_VCALL(void*, m_pOwner, 0x2d0)(m_pOwner);
                U32 id = m_234;
                auto invoke = UNK_VCALL(bool, callback, 0x38, U32, const Unk_Vec4*, const void*);
                auto pos = ((NdGameObject*)h.ToProcess())->m_boundFrame.GetLocatorWs().m_pos;
                if (invoke(callback, id, &pos, params)) m_12b = true;
            }
        }
    }
    if (!m_128) return;
    const auto& h = m_handles[0];
    if (!m_12b && h.m_pRec && h.m_id && h.m_pRec->m_pProcess &&
        h.m_pRec->m_pProcess->field_8c == h.m_id)
        return;
    auto* active = UNK_AT(void*, m_pOwner, 0x2788);
    if (UNK_VCALL(I32, active, 0x78, U32)(active, m_234) == -1) {
        m_count = 0;
        m_128 = false;
        m_23c = Frame();
    }
}

// @func 0x00449510
void Unk_14b54b0::InstantPickup()
{
    for (U32 i = 0; i < m_count; ++i) {
        Process* obj = m_handles[i].ToProcess();
        if (!obj) continue;
        U32 item = 0;
        if (sub_0bebb00(obj->field_38, 0x5904944a))
            item = UNK_AT(U32, obj, 0x500);
        else if (sub_0bebb00(obj->field_38, 0x9df97f47))
            item = UNK_AT(U32, obj, 0x758);
        U32 name = obj->field_a8;
        U32 kind = UNK_VCALL(U32, obj, 0x190)(obj);
        auto* pInteractCtrl = UNK_VCALL(NdInteractControl*, obj, 0x1e8)(obj);
        RECON_ASSERT(pInteractCtrl, "pInteractCtrl",
                     "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-pickup.cpp",
                     "InstantPickup", 271);
        sub_07ad600(pInteractCtrl, obj, m_pOwner, false);
        Unk_BoxedValue a = {name, 0, 3}, b = {item, 0, 3}, c = {kind, 0, 3}, empty = {};
        sub_0777390(&g_1642b90, 0x04f6a0ea, &a, &b, &c, &empty);
        sub_04f61f0(g_15eed78);
        if (i == 0) {
            auto* seq = sub_049dc80(m_pOwner);
            void* block = seq->m_blockHeap.sub_0c648e0();
            I64 used = seq->m_blockHeap.field_38;
            if (I64(seq->field_10) < used) seq->field_10 = used;
            if (block) *(U32*)block = 0;
            else {
                sub_0c84610(6);
                sub_0c84a70("AllocMessage() - Out of memory in m_messageHeap.\n");
            }
            seq->sub_07f4500(0x4e067400, block);
        }
    }
    m_count = 0;
    m_128 = false;
    m_23c = Frame();
}
