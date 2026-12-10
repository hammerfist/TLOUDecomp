// t1ps4/src/game/interactable/interactable.cpp (TU 359, 0x2d1c50..0x2d336b, 9 functions).
// Reconstruction by o55-gint-2.  Path from the assert strings ('pSelf->GetInteractControl() ==
// this' in NotifyInteracted and ActivatePermanentIcon).
//
// Unk_GameInteractControl (declared in unk/nd-interactable.h; vtable address point 0x14a24b8,
// D1 at +0xf0 0x2d3340): the game-side interact control on top of NdInteractControl, base of the
// controls of ProcessPickup, ConversationPiece, CarryObjectStand, the melee interactables and
// more (its +0xb8 / +0xe8 appear in 22 vtables).  It reports the interaction icons of the player
// to the HUD of the player's screen (hud.cpp, g_15ff120 + screen * 0x5f0), counts player stats
// when an object is interacted with, and keeps a permanent icon request.
//
// Not reconstructed (left out, see the report): 0x2d22f0 (+0xc0: returns a BoundFrame through
// sret and takes five arguments, declared `void vf_c0()` in unk/nd-interactable.h), 0x2d2b90 (+0xc8,
// camera-direction maths), 0x2d2ef0 (+0x78, interaction position: target spawner / joint /
// object locator) and the destructors 0x2d3340 / 0x2d3350 (inline in the header; emitted with
// the vtable, whose key function +0x78 is not reconstructed).
//
// Names with image evidence: NotifyInteracted, ActivatePermanentIcon (assert function names).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/ndlib-util.h"         // sub_0be8750
#include "unk/startup.h"            // g_1524a70
#include "unk/level.h"              // Unk_GameIface
#include "unk/bound-frame.h"
#include "unk/game-object.h"
#include "unk/gamelib-script.h"     // sub_0bebb00
#include "unk/nd-interactable.h"
#include "unk/game-interactable.h"  // g_158b9c8
#include "unk/game-player.h"        // g_0015eed78, g_15f5110, player stats
#include "unk/game-net.h"           // Unk_HudInteractRecord, g_15ff120, g_160e650
#include "unk/joint-modifiers.h"    // sub_0a74fc0 (clock.cpp)

#define INTERACTABLE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/interactable/interactable.cpp"

// Unk_GameIface slot +0x80: screen index of a player handle (declared without arguments in
// unk/level.h; nd-interactable.cpp calls it the same way) [V 0x2d1d8c].
static inline U32 Unk_ScreenOf(Unk_ProcessHandleRec* pRec, U32 id)
{
    Unk_GameIface* p = g_1524a70.field_00;
    typedef U32 (*Fn)(Unk_GameIface*, Unk_ProcessHandleRec*, U32);
    return ((Fn)(*(void***)p)[0x80 / 8])(p, pRec, id);
}

// Control slots called with more arguments than unk/nd-interactable.h declares [V]:
// +0xa8 takes the interactable (0x2d2062, 0x2d2aa6), +0xc0 returns a BoundFrame through sret
// with five arguments (0x2d1ce7).
static inline U32 Unk_CtrlVfA8(NdInteractControl* pCtrl, const void* pObj)
{
    typedef U32 (*Fn)(NdInteractControl*, const void*);
    return ((Fn)(*(void***)pCtrl)[0xa8 / 8])(pCtrl, pObj);
}
static inline BoundFrame Unk_CtrlVfC0(NdInteractControl* pCtrl, const Unk_InteractDef* pDef, const void* a,
                                      const void* b, Unk_Vec4* pOut0, Unk_Vec4* pOut1)
{
    typedef BoundFrame (*Fn)(NdInteractControl*, const Unk_InteractDef*, const void*, const void*,
                             Unk_Vec4*, Unk_Vec4*);
    return ((Fn)(*(void***)pCtrl)[0xc0 / 8])(pCtrl, pDef, a, b, pOut0, pOut1);
}

static inline void* Unk_ScreenHud(U32 screen)
{
    return g_15ff120 + (U64)screen * 0x5f0;
}

// @func 0x002d1c50
bool Unk_GameInteractControl::vf_e8()
{
    return ((m_flags & 0x20) | g_15f5110[0x2e2]) != 0;
}

// @func 0x002d1c70
// INFERRED: per-frame HUD report.  c set: the interactable's icon for the player (not for
// ProcessPickups or processed weapons) through hud 0x610e80; c clear: the icon (0xf2976190 by
// default) when the control is enabled, through hud 0x611210.  d: availability already decided
// (0 starts the timer at +0x30).
void Unk_GameInteractControl::vf_b8(const void* a, const void* b, bool c, I32 d, bool e)
{
    const Unk_InteractDef* pDef = sub_07ac430();
    Unk_Vec4 out0(_mm_setzero_ps());
    Unk_Vec4 out1(_mm_setzero_ps());
    BoundFrame frame;
    if (a)
        frame = Unk_CtrlVfC0(this, pDef, a, b, &out0, &out1);
    const Process* pObj = (const Process*)a;
    const Process* pWho = (const Process*)b;
    if (c) {
        if (pWho && pWho->field_30 == 0xa5a63e9b
            && !Unk_TypeRecordIsA(pObj->field_38, &g_158b9c8)
            && !Unk_TypeRecordIsA(pObj->field_38, &g_160e650)) {
            const U32 screen = Unk_ScreenOf(pWho->m_pHandle, pWho->field_8c);
            const U32 icon = vf_98(pObj, (Process*)pWho);
            if (icon) {
                Unk_HudInteractRecord rec;
                BoundFrame copy(frame);
                rec.m_icon = icon;
                rec.m_pRec = pObj->m_pHandle;
                rec.m_id = pObj->field_8c;
                rec.field_18 = g_1524a70.field_18->field_90.m_frame;
                rec.m_avail = GetAvailability(pObj, pWho->m_pHandle, pWho->field_8c);
                rec.field_24 = e;
                rec.field_2d = 1;
                rec.m_frame = copy;
                rec.field_b0 = 0;
                rec.field_b4 = 0;
                rec.field_90 = out0;
                rec.field_a0 = out1;
                sub_0610e80(Unk_ScreenHud(screen), &rec);
            }
        }
        field_28 = g_1524a70.field_18->field_38;
        return;
    }
    if (!sub_07ae640())
        return;
    if (pWho && pWho->field_30 == 0xa5a63e9b) {
        if (d == 0 && m_time == 0)
            m_time = g_1524a70.field_18->field_90.m_frame;
        const U32 screen = Unk_ScreenOf(pWho->m_pHandle, pWho->field_8c);
        const U32 hudIcon = vf_98(pObj, (Process*)pWho);
        const U32 icon = hudIcon ? hudIcon : 0xf2976190;
        Unk_HudInteractRecord rec;
        BoundFrame copy(frame);
        rec.m_icon = icon;
        Unk_ProcessHandleRec* pRec = NULL;
        U32 id = 0;
        if (pObj) {
            pRec = pObj->m_pHandle;
            id = pObj->field_8c;
        }
        rec.m_pRec = pRec;
        rec.m_id = id;
        rec.field_18 = g_1524a70.field_18->field_90.m_frame;
        rec.m_avail = GetAvailability(pObj, pWho->m_pHandle, pWho->field_8c);
        rec.field_24 = e;
        rec.field_2d = pObj != NULL;
        rec.m_frame = copy;
        rec.field_90 = Unk_Vec4(_mm_setzero_ps());
        rec.field_a0 = Unk_Vec4(_mm_setzero_ps());
        rec.field_b0 = 0;
        rec.field_b4 = 0;
        rec.field_20 = Unk_CtrlVfA8(this, pObj);
        rec.field_28 = 0;
        rec.field_2c = 0;
        sub_0611210(Unk_ScreenHud(screen), &rec);
    }
    m_selFrame = g_1524a70.field_18->field_38;
}

// @func 0x002d20d0
// Name: NotifyInteracted [string-evidence: assert function name].  Event 0xfe27e7e to the player
// stats with the icon (or the definition id), then the stat counters of the definition (+0xcc
// over the 39 ids 0x2545d<1..39>, +0xd0 over the 30 ids 0x3d36235a<1..30>, kind 10 only).
void Unk_GameInteractControl::vf_e0(const void* a, Process* pWho)
{
    if (pWho && pWho->field_30 == 0xa5a63e9b) {
        Unk_ScreenOf(pWho->m_pHandle, pWho->field_8c);   // UNRESOLVED: result unused
        m_flags &= ~0x400;
    }
    field_38 = g_1524a70.field_18->field_58;
    if (!a)
        return;
    NdGameObject* pSelf = (NdGameObject*)a;
    RECON_ASSERT(pSelf->vf_1e8() == (U64)this, "pSelf->GetInteractControl() == this", INTERACTABLE_FILE,
                 "NotifyInteracted", 0x9e);
    U32 icon;
    if (sub_07ac1f0() != 0 || (icon = vf_98(a, pWho)) == 0)
        icon = m_defId;
    sub_04f5690(g_0015eed78, 0xfe27e7e, a, icon, 0, 0);

    const Unk_InteractDef* pDef = sub_07ac430();
    if (pDef->field_cc) {
        sub_04f4bd0(g_0015eed78, 1, pDef->field_cc, 0);
        if (pDef->m_type == 10) {
            I32 count = 0;
            for (I32 i = 1; i != 0x28; i++) {
                int32_t value = 0;
                sub_04f4990(g_0015eed78, &value, sub_0be8750(0x2545d, i, true));
                count += value > 0;
            }
            sub_04f49d0(g_0015eed78, count, 0x73052f94, false);
        }
    }
    if (pDef->field_d0) {
        sub_04f4bd0(g_0015eed78, 1, pDef->field_d0, 0);
        if (pDef->m_type == 10) {
            I32 count = 0;
            for (I32 i = 1; i != 0x1f; i++) {
                int32_t value = 0;
                sub_04f4990(g_0015eed78, &value, sub_0be8750(0x3d36235a, i, true));
                count += value > 0;
            }
            sub_04f49d0(g_0015eed78, count, 0x9b62bbaf, false);
        }
    }
}

// Game-object snapshot of a process (Process +0x80) when valid and of the NdGameObjectSnapshot
// type, else NULL (+0x80 is read again after sub_0a73a90, as compiled).  INFERRED helper (same
// form as conversation-piece.cpp).
static inline NdLocatableSnapshot* Unk_GoSnapshot(Process* p)
{
    if (p->field_80 && sub_0a73a90((const ProcessSnapshot*)p->field_80)) {
        const void* pRecord = sub_07dc960();
        ProcessSnapshot* s = (ProcessSnapshot*)p->field_80;
        if (s && Unk_TypeRecordIsA(s->m_pTypeRecord, pRecord))
            return (NdLocatableSnapshot*)s;
    }
    return NULL;
}

// @func 0x002d28b0
// Name: ActivatePermanentIcon [string-evidence: assert function name].  Until the clock passes
// +0x38: flag 0x400 and, for a player {pWhoRec, whoId}, the definition's permanent icon (+0x84)
// at the interaction position, through hud 0x6115d0.
void Unk_GameInteractControl::vf_100(Process* pObj, Unk_ProcessHandleRec* pWhoRec, U32 whoId)
{
    if (sub_0a74fc0()->m_frame >= (I32)field_38)
        return;
    m_flags |= 0x400;
    RECON_ASSERT(((NdGameObject*)pObj)->vf_1e8() == (U64)this, "pSelf->GetInteractControl() == this",
                 INTERACTABLE_FILE, "ActivatePermanentIcon", 0x14d);
    const Unk_InteractDef* pDef = sub_07ac430();
    if (!pWhoRec || !whoId)
        return;
    Process* pWho = pWhoRec->m_pProcess;
    if (!pWho || pWho->field_8c != whoId)
        return;
    NdLocatableSnapshot* pSnap = Unk_GoSnapshot(pWho);
    if (!pSnap)
        return;
    const bool isPlayer = sub_0bebb00(pSnap->m_pTypeRecord, 0xa5a63e9b);
    if (!pDef || !isPlayer)
        return;
    const U32 screen = Unk_ScreenOf(pWhoRec, whoId);
    const U32 icon = pDef->field_84;
    if (!icon)
        return;
    Unk_HudInteractRecord rec;
    rec.m_icon = icon;
    Unk_ProcessHandleRec* pRec = NULL;
    U32 id = 0;
    if (pObj) {
        pRec = pObj->m_pHandle;
        id = pObj->field_8c;
    }
    rec.m_pRec = pRec;
    rec.m_id = id;
    rec.field_18 = g_1524a70.field_18->field_90.m_frame;
    rec.m_avail = GetAvailability(pObj, pWhoRec, whoId);
    rec.field_20 = Unk_CtrlVfA8(this, pObj);
    rec.field_24 = 0;
    rec.field_28 = 0;
    rec.field_2c = 0;
    rec.field_2d = pObj != NULL;
    Locator loc;
    loc.m_pos = vf_78(pObj, pWhoRec, whoId, 0);
    loc.m_rot.m = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    Unk_Binding binding;
    rec.m_frame = BoundFrame(loc, binding);
    rec.field_90 = Unk_Vec4(_mm_setzero_ps());
    rec.field_a0 = Unk_Vec4(_mm_setzero_ps());
    rec.field_b0 = 0;
    rec.field_b4 = 0;
    sub_06115d0(Unk_ScreenHud(screen), &rec);
}
