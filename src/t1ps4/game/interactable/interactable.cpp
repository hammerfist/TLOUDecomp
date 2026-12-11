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
// 0x2d22f0 (+0xc0, interaction frame) reconstructed by o55-gint-3 after the slot's signature was
// corrected in unk/nd-interactable.h.
// 0x2d2b90 (+0xc8, interaction cost from the camera direction), 0x2d2ef0 (+0x78, interaction
// position: target spawner / interactor locator / joint / object locator) and the destructors
// 0x2d3340 / 0x2d3350 reconstructed by o55-gint-4 (destructors: inline in the header, emitted
// here with the vtable; vf_c8's third argument made bool: only al is tested).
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
#include "unk/game-ai.h"            // g_156feb0
#include "unk/ndlib-io.h"           // g_179f820
#include "unk/render.h"             // sub_0aa82a0, sub_0aad640
#include "unk/simd-vec.h"
#include "unk/camera.h"            // sub_074a020
#include "unk/state-script.h"      // g_1642b90, sub_0776d40
#include "unk/anim-layer.h"        // sub_09f88d0
#include <math.h>                  // acosf

#define INTERACTABLE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/interactable/interactable.cpp"

// Unk_GameIface slot +0x80: screen index of a player handle (declared without arguments in
// unk/level.h; nd-interactable.cpp calls it the same way) [V 0x2d1d8c].
static inline U32 Unk_ScreenOf(Unk_ProcessHandleRec* pRec, U32 id)
{
    Unk_GameIface* p = g_1524a70.field_00;
    typedef U32 (*Fn)(Unk_GameIface*, Unk_ProcessHandleRec*, U32);
    return ((Fn)(*(void***)p)[0x80 / 8])(p, pRec, id);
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
        frame = vf_c0(pDef, a, b, &out0, &out1);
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
        rec.field_20 = vf_a8(pObj);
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

// Lane i (0..2, any other value: lane 3) of v replaced by lane i of src.  INFERRED helper: the
// original selects the lane with a switch (cmp 2 / cmp 1 / test, then vblendps 4 / 2 / 1 / 8).
static inline __m128 Unk_InsertLane(__m128 v, I32 i, __m128 src)
{
    switch (i) {
    case 0:  return _mm_blend_ps(v, src, 1);
    case 1:  return _mm_blend_ps(v, src, 2);
    case 2:  return _mm_blend_ps(v, src, 4);
    default: return _mm_blend_ps(v, src, 8);
    }
}

// Object slot +0x6c0 tested as a bool (al) [V 0x2d2380]; unk/game-object.h declares it void.
static inline bool Unk_ObjVf6c0(const void* pObj)
{
    typedef bool (*Fn)(const void*);
    return (*(Fn**)pObj)[0x6c0 / 8](pObj);
}

// @func 0x002d22f0
// INFERRED role: frame of the interaction point.  ProcessRagdolls (and NPCs whose +0x6c0 is set)
// use the draw control's position.  For a player and a definition with +0xa4 set, the point
// slides along the object's box on axis +0xa8: the box centre moved to the min / max face on
// that axis gives a segment, whose screen projection is intersected with the perpendicular
// through the screen centre; pOut0 / pOut1 receive -(extent before) / (extent after) the point
// on that axis, capped at +0xac.  Otherwise the position comes from vf_78.
BoundFrame Unk_GameInteractControl::vf_c0(const Unk_InteractDef* pDef, const void* a, const void* b,
                                          Unk_Vec4* pOut0, Unk_Vec4* pOut1)
{
    *pOut0 = Unk_Vec4(_mm_setzero_ps());
    *pOut1 = Unk_Vec4(_mm_setzero_ps());
    Process* pObj = (Process*)a;
    const Process* pWho = (const Process*)b;
    if (Unk_TypeRecordIsA(pObj->field_38, &g_1569448)
        || (Unk_TypeRecordIsA(pObj->field_38, g_156feb0) && Unk_ObjVf6c0(pObj))) {
        Unk_Vec4 pos(*(const Unk_Vec4*)sub_0acf4e0(sub_07e0050(pObj)));
        Unk_Binding binding;
        return BoundFrame(pos, binding);
    }
    Unk_ProcessHandleRec* pWhoRec = NULL;
    U32 whoId = 0;
    if (pWho) {
        if (pWho->field_30 == 0xa5a63e9b && pDef->field_a4
            && Unk_TypeRecordIsA(pObj->field_38, g_1646278)) {
            const void* pCam = sub_0aa82a0(Unk_ScreenOf(pWho->m_pHandle, pWho->field_8c));
            const U8* pAnim = (const U8*)sub_07dea90(pObj);
            const __m128* pBox = *(const __m128* const*)(pAnim + 0xf0);
            const __m128 one = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
            const __m128 lo = pBox[0];
            const __m128 hi = pBox[1];
            const __m128 centre = _mm_mul_ps(_mm_add_ps(_mm_blend_ps(lo, one, 8), _mm_blend_ps(hi, one, 8)),
                                             _mm_set1_ps(0.5f));
            const __m128 p0 = Unk_InsertLane(centre, pDef->field_a8, lo);
            const __m128 p1 = Unk_InsertLane(centre, pDef->field_a8, hi);
            const __m128* m = (const __m128*)(pAnim + 0xb0);
            Unk_Vec4 w0(_mm_add_ps(m[3], _mm_add_ps(_mm_mul_ps(UnkV_Splat2(p0), m[2]),
                                   _mm_add_ps(_mm_mul_ps(UnkV_Splat0(p0), m[0]), _mm_mul_ps(UnkV_Splat1(p0), m[1])))));
            Unk_Vec4 w1(_mm_add_ps(m[3], _mm_add_ps(_mm_mul_ps(UnkV_Splat2(p1), m[2]),
                                   _mm_add_ps(_mm_mul_ps(UnkV_Splat0(p1), m[0]), _mm_mul_ps(UnkV_Splat1(p1), m[1])))));
            float x0, y0, x1, y1;
            sub_0aad640(pCam, &x0, &y0, &w0);
            sub_0aad640(pCam, &x1, &y1, &w1);
            const float dx = x1 - x0;
            const float dy = y1 - y0;
            const float len = _mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(dy * dy + dx * dx))) + 0.0001f;   // vsqrtss (no errno path) [V]
            const float nx = dy / len;
            const float ny = -dx / len;
            const float cx = (float)g_179f820.field_08 * 0.5f;
            const float cy = (float)g_179f820.field_0c * 0.5f;
            const float dist = (nx * cx + ny * cy) - (x0 * nx + y0 * ny);
            float t;
            if (x0 != x1)
                t = ((cx - nx * dist) - x0) / dx;
            else if (y0 != y1)
                t = ((cy - ny * dist) - y0) / dy;
            else
                t = 0.0f;
            t = 0.0f > t ? 0.0f : t;
            t = 1.0f < t ? 1.0f : t;
            const __m128 d = _mm_sub_ps(w1.m, w0.m);
            const __m128 point = _mm_add_ps(w0.m, _mm_mul_ps(d, _mm_set1_ps(t)));
            const float segLen = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)));
            float before = t * segLen;
            float after = (1.0f - t) * segLen;
            const float cap = pDef->field_ac;
            before = before < cap ? before : cap;
            after = after < cap ? after : cap;
            pOut0->m = Unk_InsertLane(pOut0->m, pDef->field_a8, _mm_set1_ps(-before));   // +0xa8 read again [V 0x2d2729]
            pOut1->m = Unk_InsertLane(pOut1->m, pDef->field_a8, _mm_set1_ps(after));
            Locator loc = ((NdLocatableObject*)pObj)->m_boundFrame.GetLocatorWs();
            loc.m_pos.m = point;
            Unk_Binding binding;
            return BoundFrame(loc, binding);
        }
        pWhoRec = pWho->m_pHandle;
        whoId = pWho->field_8c;
    }
    Locator loc;
    loc.m_pos = vf_78(pObj, pWhoRec, whoId, 0);
    loc.m_rot.m = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    Unk_Binding binding;
    return BoundFrame(loc, binding);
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
    rec.field_20 = vf_a8(pObj);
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

// Slot +0x230 of the object at the player's +0x1138, tested as a bool (al) [V 0x2d2e5d, 0x2d2e92].
// INFERRED helper: neither the player's layout at +0x1138 nor the slot is declared in a header.
static inline bool Unk_PlayerVf230(const Process* pPlayer)
{
    void* p = *(void* const*)((const U8*)pPlayer + 0x1138);
    typedef bool (*Fn)(void*);
    return (*(Fn**)p)[0x230 / 8](p);
}

// @func 0x002d2b90
// INFERRED role: interaction cost for the player b (lower is better [I]; melee-interactable.cpp
// subtracts from it): lane 0 = 10 * angle (radians) between the camera's forward axis and the
// direction from the camera to the interaction position (vf_78) + the definition's base cost
// (+0x6c when sub_0649970() > 2, else +0x68); lane 1 = definition +0x70.  (FLT_MAX, 1, 0, 0) when
// there is no definition / object / player, the control is unavailable (sub_07ae640), c is set
// and the position is outside the camera (unless +0x88), or the +0xc4 player condition fails.
__m128 Unk_GameInteractControl::vf_c8(const void* a, const void* b, bool c)
{
    const Unk_InteractDef* pDef = sub_07ac430();
    Process* pWho = (Process*)b;
    const Process* pPlayer = sub_049c950(pWho);
    const __m128 kNone = _mm_setr_ps(3.40282347e+38f, 1.0f, 0.0f, 0.0f);   // 0x10c3bf0 [V]
    if (!pDef || !a)
        return kNone;
    if (!pPlayer)
        return kNone;
    if (!sub_07ae640())
        return kNone;
    Unk_ProcessHandleRec* pRec = NULL;
    U32 id = 0;
    if (pWho) {
        pRec = pWho->m_pHandle;
        id = pWho->field_8c;
    }
    const U32 screen = Unk_ScreenOf(pRec, id);
    const __m128 camPos = sub_074a020(screen).m_pos.m;
    const __m128 q = sub_074a020(screen).m_rot.m;
    const float base = *(sub_0649970() > 2u ? &pDef->field_6c : &pDef->field_68);   // cmova (unsigned) [V]
    // Camera forward axis: third column of the rotation of q, w lane = 2(yz - wx) - 1 as compiled.
    const __m128 x = UnkV_Splat0(q);
    const __m128 y = UnkV_Splat1(q);
    const __m128 z = UnkV_Splat2(q);
    const __m128 w = UnkV_Splat3(q);
    const __m128 xz_wy = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    const __m128 yz_wx = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    const __m128 sq = _mm_mul_ps(q, q);
    const __m128 xx_yy = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat1(sq)));
    __m128 fwd = _mm_unpackhi_ps(_mm_unpackhi_ps(xz_wy, xx_yy), yz_wx);
    fwd = _mm_add_ps(_mm_add_ps(fwd, fwd), _mm_setr_ps(0.0f, 0.0f, 1.0f, -1.0f));   // 0x10c3c00 [V]
    pRec = NULL;
    id = 0;
    if (pWho) {
        pRec = pWho->m_pHandle;
        id = pWho->field_8c;
    }
    const Unk_Vec4 pos = vf_78((Process*)a, pRec, id, 0);
    const __m128 back = _mm_sub_ps(_mm_setzero_ps(), fwd);
    const __m128 d = _mm_sub_ps(pos.m, camPos);
    const __m128 dir = UnkV_NormalizeOr(d, UnkV_Dot3(d, d), back);
    // UNRESOLVED: the world locator of b is computed and not used (call kept, 0x2d2dcd).
    ((NdLocatableObject*)pWho)->m_boundFrame.GetLocatorWs();
    const float angle = acosf(_mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(dir, fwd))));
    const float second = pDef->field_70;
    if (c && !pDef->field_88) {
        if (!sub_0aaae10(sub_0aa82a0(screen), &pos))
            return kNone;
    }
    if (pDef->field_c4 == 2 && Unk_PlayerVf230(pPlayer))
        return kNone;
    if (pDef->field_c4 == 1 && !Unk_PlayerVf230(pPlayer))
        return kNone;
    return _mm_setr_ps(angle * 10.0f + base, second, 0.0f, 0.0f);
}

// Game-object slot +0x1f0: locator for the interactor {pWhoRec, whoId}, returned by value (sret
// rdi, object rsi, rdx, ecx) [V 0x2d329c..0x2d32b2]; unk/game-object.h declares it
// U64 vf_1f0(U64, U64, U64) (base 0x38460 writes a zero position and the identity-like constant
// 0x108da40).  INFERRED helper until that declaration is corrected.
static inline Locator Unk_ObjVf1f0(Process* pObj, Unk_ProcessHandleRec* pWhoRec, U32 whoId)
{
    typedef Locator (*Fn)(Process*, Unk_ProcessHandleRec*, U32);
    return (*(Fn**)pObj)[0x1f0 / 8](pObj, pWhoRec, whoId);
}

// @func 0x002d2ef0
// INFERRED role: interaction position.  The definition's offset (+0x48..+0x50) is rotated by, and
// added to, a locator chosen in this order: the target spawner +0x1c (when not found, a script
// error and the object's locator), the object's slot +0x1f0 for a live interactor when flag 0x100
// is set, the object's joint +0x18 (when >= 0), the object's locator (definition +0x44, unless
// the object is a ProcessRagdoll or an NPC whose +0x6c0 is set); otherwise the object's rotation
// with the draw control's position.  Zero without object or definition.
Unk_Vec4 Unk_GameInteractControl::vf_78(Process* pObj, Unk_ProcessHandleRec* pWhoRec, U32 whoId, U32 c)
{
    Unk_Vec4 result(_mm_setzero_ps());
    const Unk_InteractDef* pDef = sub_07ac430();
    if (!pObj || !pDef)
        return result;
    // w lane = y: the w of the three-float vector is undefined and compiled as +0x4c [V 0x2d2fd3].
    const __m128 off = _mm_setr_ps(pDef->field_48, pDef->field_4c, pDef->field_50, pDef->field_4c);
    bool useDraw;
    if (Unk_TypeRecordIsA(pObj->field_38, g_156feb0))
        useDraw = Unk_ObjVf6c0(pObj);
    else
        useDraw = Unk_TypeRecordIsA(pObj->field_38, &g_1569448);
    if (field_1c) {
        EntitySpawner* pSpawner = sub_07a0730(g_1524a70.field_48, field_1c);
        if (pSpawner) {
            const Locator loc = sub_0795d20(pSpawner);
            result.m = _mm_add_ps(UnkQ_Rotate(loc.m_rot.m, _mm_add_ps(_mm_setzero_ps(), off)), loc.m_pos.m);
        } else {
            // Both names are the empty string at 0x10c3cd8 [V].
            sub_0776d40(&g_1642b90, "Target spawner %s not found for interactable %s\n", "", "");
            const Locator loc = ((NdLocatableObject*)pObj)->m_boundFrame.GetLocatorWs();
            result.m = _mm_add_ps(UnkQ_Rotate(loc.m_rot.m, _mm_add_ps(_mm_setzero_ps(), off)), loc.m_pos.m);
        }
    } else if (pWhoRec && whoId && pWhoRec->m_pProcess && pWhoRec->m_pProcess->field_8c == whoId
               && (m_flags & 0x100)) {
        const Locator loc = Unk_ObjVf1f0(pObj, pWhoRec, whoId);
        result.m = _mm_add_ps(UnkQ_Rotate(loc.m_rot.m, off), loc.m_pos.m);
    } else if (field_18 >= 0) {
        const Locator* pJoint = sub_09f6a80(sub_09f88d0(sub_07dcc00(pObj)), field_18);
        result.m = _mm_add_ps(UnkQ_Rotate(pJoint->m_rot.m, off), pJoint->m_pos.m);
    } else if (!useDraw && pDef->field_44) {
        const Locator loc = ((NdLocatableObject*)pObj)->m_boundFrame.GetLocatorWs();
        result.m = _mm_add_ps(UnkQ_Rotate(loc.m_rot.m, off), loc.m_pos.m);
    } else {
        const Locator loc = ((NdLocatableObject*)pObj)->m_boundFrame.GetLocatorWs();
        const __m128 p = UnkQ_Rotate(loc.m_rot.m, off);
        result.m = _mm_add_ps(p, *(const __m128*)sub_0acf4e0(sub_07e0050(pObj)));
    }
    return result;
}

// Destructors: inline in unk/nd-interactable.h (empty body; the subclasses' D1 tail-call
// NdInteractControl's D1 directly), emitted here with the vtable, whose key function is vf_78.
// @func 0x002d3350 sym=_ZN23Unk_GameInteractControlD0Ev
// @func 0x002d3340 sym=_ZN23Unk_GameInteractControlD1Ev
