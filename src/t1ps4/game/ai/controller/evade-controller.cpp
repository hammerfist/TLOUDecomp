// t1ps4/src/game/ai/controller/evade-controller.cpp (TU 181, 0x15a260..0x15cddd, 33 functions;
// 31 reconstructed here).  Reconstruction by o55-gctl-2.  Path from the assert strings of
// GetCollideGesturePhase (0x15c540).
//
// The NPC evade controller (class Unk_EvadeController in unk/ai-controller.h, name INFERRED from
// the file name; vtable vt_1492578, 29 slots, 0x80 bytes).  Two actions (+0x18, +0x38), the
// "collide" gestures (four gesture ids, chosen by the side the other object is on: 0x15cbe0),
// and per-player capsule tests (0x15c620 / 0x15c7b0).  sub_015a4b0 sets bit 16 of the dword at
// +0x23 of each nearby friendly player's nav blocker (NdGameObject +0x260) [V].
//
// Not reconstructed (claims released, see the report): 0x15abe0 (3374 bytes, called by slot
// +0xc8) and 0x15ba60 (2781 bytes, called by slot +0xa0).
#include <float.h>
#include <stddef.h>
#include <stdint.h>

#include "unk/ai-controller.h"
#include "unk/anim-layer.h"       // AnimAction
#include "unk/assert.h"
#include "unk/bound-frame.h"
#include "unk/feature.h"          // Unk_FeatureSeg, Unk_SegSegResult, sub_08dc430
#include "unk/game-ai.h"          // sub_0095ba0, GetPlayer, sub_0869210, sub_0869230, sub_01b6660
#include "unk/game-net.h"         // Unk_ScopedProcessWriteLock, sub_037dc60
#include "unk/game-object.h"      // NdGameObject, g_1645f10, sub_0870fc0
#include "unk/gamelib-script.h"   // sub_07dcc00, sub_0bebb00
#include "unk/process.h"
#include "unk/simd-vec.h"

#define EVADE_CONTROLLER_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/controller/evade-controller.cpp"

static inline NdGameObject* Unk_NavCharGameObject(Unk_NavCharacter* p)
{
    return (NdGameObject*)(void*)p;
}

// The player's collision object at +0x1e30 (nd-player-collision.cpp), slot +0x70: a float
// (height [I]). [V 0x15a5e8]  File-local: no other TU reconstructed so far calls this slot.
static inline float Unk_PlayerCollisionVf70(NdGameObject* pPlayer)
{
    void* pColl = (U8*)pPlayer + 0x1e30;
    typedef float (*Fn)(void*);
    return ((Fn)(*(void***)pColl)[0x70 / 8])(pColl);
}

// Nav blocker (NdGameObject +0x260, SetNavBlocker): the unaligned dword at +0x23, bit 16 (byte
// +0x25 bit 0) [V 0x15a6d9].  File-local view; the blocker's layout is UNRESOLVED (the access
// looks like a bit-field [I]).
struct __attribute__((packed)) Unk_NavBlockerBits
{
    U8  pad_00[0x23];
    U32 m_bits;   // +0x23 [V]
};
static inline void Unk_NavBlockerSetBit16(void* pBlocker, bool b)
{
    Unk_NavBlockerBits* p = (Unk_NavBlockerBits*)pBlocker;
    p->m_bits = (p->m_bits & 0xfffeffff) | ((U32)b << 16);
}

// Inlined clear of the capsule set: margin and the three counts (+0x200..+0x21b). [V 0x15c686]
static inline void Unk_EvadeCapsulesReset(Unk_EvadeCapsules* p)
{
    p->m_margin = _mm_setzero_ps();
    p->m_numA = 0;
    p->m_numB = 0;
    p->m_numPairs = 0;
}

// @func 0x0015a2c0
// Constructor (emitted, no callers: the factory inlines it).
Unk_EvadeController::Unk_EvadeController()
{
    field_60 = _mm_setzero_ps();
    field_70 = 0;
    field_74 = 0.0f;
    field_78 = false;
    field_79 = false;
    field_7a = true;
    field_7b = false;
}

// @func 0x0015a260
// Factory: a new controller (0x80 bytes).  Caller 0x12fb20.
Unk_EvadeController* sub_015a260()
{
    return new Unk_EvadeController;
}

// @func 0x0015a310
// Slot +0x10: the base Init.
void Unk_EvadeController::Init(Unk_NavCharacter* pNavChar, Unk_NavControl* pNavControl)
{
    Unk_AnimActionController::Init(pNavChar, pNavControl);
}

// @func 0x0015a320
// Slot +0x38: while a collide gesture plays (slot +0xb0), stop the gestures unless sub_015a390
// holds (inlined); then update the players' nav blockers.
void Unk_EvadeController::CtrlVf38()
{
    if (vf_b0(NULL) && !sub_015a390())
        sub_015a3f0();
    sub_015a4b0();
}

// @func 0x0015a390
// Enabled, and neither sub_0870fc0 nor sub_0869260 nor (unless field_78) sub_0869230 holds.
// No callers (inlined into CtrlVf38).
bool Unk_EvadeController::sub_015a390() const
{
    if (!field_7a)
        return false;
    Unk_NavCharacter* pChar = GetCharacter();
    if (sub_0870fc0(Unk_NavCharProcess(pChar)))
        return false;
    if (sub_0869260(pChar))
        return false;
    if (!field_78 && sub_0869230((Character*)(void*)pChar))
        return false;
    return true;
}

// @func 0x0015a3f0
// Stop each of the four collide gestures that plays.
void Unk_EvadeController::sub_015a3f0()
{
    Unk_GestureController* pGc = Unk_ProcessGestureController(Unk_NavCharProcess(GetCharacter()));
    if (!pGc)
        return;
    U32 index = Unk_GestureCtrlFind(pGc, 0x9a2b3b1f);
    if (index != 0xffffffff)
        Unk_GestureCtrlStop(pGc, index, 0);
    index = Unk_GestureCtrlFind(pGc, 0xac8842b8);
    if (index != 0xffffffff)
        Unk_GestureCtrlStop(pGc, index, 0);
    index = Unk_GestureCtrlFind(pGc, 0x35f945d2);
    if (index != 0xffffffff)
        Unk_GestureCtrlStop(pGc, index, 0);
    index = Unk_GestureCtrlFind(pGc, 0x035a3c75);
    if (index != 0xffffffff)
        Unk_GestureCtrlStop(pGc, index, 0);
}

// @func 0x0015a4b0
// Under the process write lock, for every player process (type 0xa5a63e9b) of sub_037dc60:
// "close" when within 1.2 m on the XZ plane and the two vertical extents (eye height of the
// character, slot +0x70 of the player's collision object) overlap; "moving" from the nav
// state (sub_086b7d0, sub_086b870 > 0.5); then sub_015cca0.
void Unk_EvadeController::sub_015a4b0()
{
    if (!field_7a)
        return;
    Unk_ScopedProcessWriteLock lock("", 0, "");
    Unk_NavCharacter* pChar = GetCharacter();
    Unk_Vec4 myPos = Unk_NavCharLocatable(pChar)->m_boundFrame.GetLocatorWs().m_pos;
    Process* players[16];
    U32 count = sub_037dc60(players, 16);
    for (U32 i = 0; i < count; i++) {
        NdGameObject* pPlayer = static_cast<NdGameObject*>(players[i]);
        if (!sub_0bebb00(pPlayer->field_38, 0xa5a63e9b))
            continue;
        Unk_Vec4 pos = pPlayer->m_boundFrame.GetLocatorWs().m_pos;
        __m128 d = _mm_sub_ps(myPos.m, pos.m);
        d = _mm_mul_ps(d, d);
        bool close;
        if (UnkV_AllTrue(_mm_cmplt_ps(_mm_set1_ps(1.44f), _mm_add_ps(UnkV_Splat0(d), UnkV_Splat2(d))))) {
            close = false;
        } else {
            __m128 eye = sub_08725d0(pChar).m;
            __m128 h = UnkV_Splat0(_mm_set_ss(Unk_PlayerCollisionVf70(pPlayer)));
            __m128 half = _mm_set1_ps(0.5f);
            __m128 myMid = _mm_add_ps(UnkV_Splat1(myPos.m), _mm_mul_ps(eye, half));
            __m128 mid = _mm_add_ps(UnkV_Splat1(pos.m), _mm_mul_ps(h, half));
            __m128 ext = _mm_mul_ps(_mm_add_ps(eye, h), half);
            close = UnkV_AllTrue(_mm_cmplt_ps(UnkV_Abs(_mm_sub_ps(myMid, mid)), ext));
        }
        bool moving = sub_086b7d0(pChar) && sub_086b870(pChar) > 0.5f;
        sub_015cca0(pPlayer, moving, close);
    }
}

// @func 0x0015a720
// Slot +0x40 (per-frame update [I]): update both actions, keep the phase of m_action18; while
// field_78 is set and m_action38 does not run, clear it (unless the NPC's buddy logic object
// says no) and call sub_0869210; reset finished actions (m_1c >= 2).
void Unk_EvadeController::UpdateStatus()
{
    void* pAc = sub_07dcc00(Unk_NavCharProcess(GetCharacter()));
    m_action18.Update(pAc);
    m_action38.Update(pAc);
    field_74 = m_action18.GetAnimPhase(pAc);
    if (field_78) {
        U32 state = m_action38.m_1c;
        Character* pNpc = sub_0095ba0(Unk_NavCharProcess(GetCharacter()));
        bool done = state != 1;
        if (done && pNpc) {
            void** pHolder = *(void***)((U8*)pNpc + 0xf78);
            if (pHolder && *pHolder)
                done = sub_01b6660(*pHolder, pNpc);
        }
        if (done) {
            field_78 = false;
            sub_0869210((Character*)(void*)GetCharacter(), "", 0, "");
        }
    }
    if (m_action18.m_1c >= 2)
        m_action18.Reset();
    if (m_action38.m_1c >= 2)
        m_action38.Reset();
}

// @func 0x0015a810
// Slot +0x60: m_action18 runs (slot +0xd0) and its phase is below 1/3.
bool Unk_EvadeController::CtrlVf60() const
{
    return vf_d0() && field_74 < 0.333333f;
}

// @func 0x0015a850
// Slot +0xd0: m_action18 runs.
bool Unk_EvadeController::vf_d0() const
{
    return m_action18.m_1c == 1;
}

// @func 0x0015a860
// Slot +0xb0: one of the four collide gestures plays; its slot index goes to *pIndex.
bool Unk_EvadeController::vf_b0(U32* pIndex) const
{
    Unk_GestureController* pGc = Unk_ProcessGestureController(Unk_NavCharProcess(GetCharacter()));
    if (!pGc)
        return false;
    U32 index = Unk_GestureCtrlFind(pGc, 0x9a2b3b1f);
    if (index == 0xffffffff)
        index = Unk_GestureCtrlFind(pGc, 0xac8842b8);
    if (index == 0xffffffff)
        index = Unk_GestureCtrlFind(pGc, 0x35f945d2);
    if (index == 0xffffffff)
        index = Unk_GestureCtrlFind(pGc, 0x035a3c75);
    if (index == 0xffffffff)
        return false;
    if (pIndex)
        *pIndex = index;
    return true;
}

// @func 0x0015a8f0
// Slot +0x58: empty.
void Unk_EvadeController::CtrlVf58()
{
}

// @func 0x0015a900
// Slot +0xc8: when field_7b is set, sub_015abe0 with the direction of sub_015aa80.
bool Unk_EvadeController::vf_c8(const Unk_Vec4& a, const Unk_Vec4& b)
{
    if (!field_7b)
        return false;
    Unk_Vec4 dir = sub_015aa80(a, b);
    return sub_015abe0(dir);
}

// @func 0x0015aa80
// Horizontal unit direction from the closest point of the line a..b (projection clamped only
// above, at |b - a|) to the character (+0x110); (0, 0, -1, 0) when degenerate.  No callers
// (inlined into slot +0xc8).
Unk_Vec4 Unk_EvadeController::sub_015aa80(const Unk_Vec4& a, const Unk_Vec4& b)
{
    Unk_NavCharacter* pChar = GetCharacter();
    __m128 p0 = a.m;
    __m128 seg = _mm_sub_ps(b.m, p0);
    __m128 n = UnkV_Dot3(seg, seg);
    __m128 r = UnkV_RsqrtNR(n);
    __m128 dir = _mm_blendv_ps(_mm_set_ss(1.0f), _mm_mul_ps(seg, r), _mm_cmplt_ps(_mm_set1_ps(1e-30f), n));
    __m128 len = _mm_and_ps(_mm_mul_ps(n, r), _mm_cmple_ps(_mm_set1_ps(FLT_MIN), n));
    __m128 pos = Unk_NavCharPos110(pChar);
    __m128 t = _mm_min_ps(UnkV_Dot3(_mm_sub_ps(pos, p0), dir), len);
    __m128 d = _mm_sub_ps(pos, _mm_add_ps(p0, _mm_mul_ps(dir, t)));
    d = _mm_blend_ps(d, _mm_setzero_ps(), 2);
    return UnkV_NormalizeOr(d, UnkV_Dot3(d, d), _mm_setr_ps(0.0f, 0.0f, -1.0f, 0.0f));
}

// @func 0x0015b910
// Which side of the rotation `rot` `dir` points to: 0 along +z (cos > 0.7071), 1 along -z,
// else 2 when along +x, 3 otherwise.  `this` is not read.  No callers.
U32 Unk_EvadeController::sub_015b910(const Unk_Vec4& rot, const Unk_Vec4& dir) const
{
    __m128 q = rot.m;
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 yz_wx = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 xz = _mm_mul_ps(x, z);
    __m128 wy = _mm_mul_ps(w, y);
    __m128 sq = _mm_mul_ps(q, q);
    __m128 sqY = UnkV_Splat1(sq);
    // z axis of the rotation: 2*(xz+wy, yz-wx, -(x^2+y^2)) + (0,0,1,0)
    __m128 c = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(sq), sqY));
    __m128 fwd = _mm_unpackhi_ps(_mm_unpackhi_ps(_mm_add_ps(xz, wy), c), yz_wx);
    fwd = _mm_add_ps(_mm_add_ps(fwd, fwd), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
    __m128 v = dir.m;
    float f = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(v, fwd)));
    if (f > 0.7071f)
        return 0;
    if (f < -0.7071f)
        return 1;
    // x axis of the rotation: 2*(-(y^2+z^2), xy+wz, xz-wy) + (1,0,0,0)
    __m128 xy_wz = _mm_add_ps(_mm_mul_ps(x, y), _mm_mul_ps(w, z));
    __m128 c2 = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(sqY, UnkV_Splat2(sq)));
    __m128 side = _mm_unpackhi_ps(_mm_unpackhi_ps(c2, _mm_sub_ps(xz, wy)), xy_wz);
    side = _mm_add_ps(_mm_add_ps(side, side), _mm_set_ss(1.0f));
    float g = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(v, side)));
    return g > 0.0f ? 2 : 3;
}

// @func 0x0015ba20
// Slot +0xa0: sub_015ba60 against player 0 (false without one).
bool Unk_EvadeController::vf_a0(const Locator& loc)
{
    bool result = false;
    if (Character* pPlayer = GetPlayer(0))
        result = sub_015ba60(loc, pPlayer);
    return result;
}

// @func 0x0015c540
// Name: GetCollideGesturePhase [string-evidence: assert function name].  Phase of the collide
// gesture that plays (0 and false when none).
bool Unk_EvadeController::GetCollideGesturePhase(float* pPhase) const
{
    U32 index = 0;
    *pPhase = 0.0f;
    if (!vf_b0(&index))
        return false;
    // The original does not go on after either failed assert: both trap and return true.
    Character* pNpc = sub_0095ba0(Unk_NavCharProcess(GetCharacter()));
    if (!pNpc) {
        RECON_ASSERT_FAIL("pNpc", EVADE_CONTROLLER_FILE, "GetCollideGesturePhase", "", 0x30f);
        return true;
    }
    Unk_GestureController* pGestureController = Unk_ProcessGestureController(pNpc);
    if (!pGestureController) {
        RECON_ASSERT_FAIL("pGestureController", EVADE_CONTROLLER_FILE, "GetCollideGesturePhase", "", 0x314);
        return true;
    }
    *pPhase = Unk_GestureCtrlPhase(pGestureController, index);
    return true;
}

// @func 0x0015c620
// Fill pCaps with one sphere at pObj (radius 0.35) and one at pos, margin 0.1; record the pair
// (0, 0) when their XZ distance (sub_08dc430 on the flattened points) is below margin + 0.7.
// Empty and false without an NPC.  No callers (inlined into 0x15ba60).
bool Unk_EvadeController::sub_015c620(NdGameObject* pObj, const Unk_Vec4& pos, Unk_EvadeCapsules* pCaps)
{
    if (!sub_0095ba0(Unk_NavCharProcess(GetCharacter()))) {
        Unk_EvadeCapsulesReset(pCaps);
        return false;
    }
    Unk_Vec4 objPos = pObj->m_boundFrame.GetLocatorWs().m_pos;
    Unk_Vec4 p = pos;
    Unk_EvadeCapsulesReset(pCaps);
    pCaps->m_margin = _mm_set1_ps(0.1f);
    pCaps->m_a[0].m_p0 = objPos;
    pCaps->m_a[0].m_p1 = objPos;
    pCaps->m_a[0].m_radius = _mm_set1_ps(0.35f);
    pCaps->m_b[0].m_p0 = p;
    pCaps->m_b[0].m_p1 = p;
    pCaps->m_b[0].m_radius = _mm_set1_ps(0.35f);
    pCaps->m_numA = 1;
    pCaps->m_numB = 1;

    float ox = _mm_cvtss_f32(objPos.m), oz = _mm_cvtss_f32(UnkV_Splat2(objPos.m));
    float px = _mm_cvtss_f32(p.m), pz = _mm_cvtss_f32(UnkV_Splat2(p.m));
    Unk_FeatureSeg segA = { { ox, 0.0f, oz }, { ox, 0.0f, oz } };
    Unk_FeatureSeg segB = { { px, 0.0f, pz }, { px, 0.0f, pz } };
    Unk_SegSegResult res;
    sub_08dc430(&res, &segA, &segB);
    __m128 gap = _mm_sub_ps(_mm_add_ps(pCaps->m_margin.m, _mm_set1_ps(0.7f)), _mm_set1_ps(res.m_dist));
    if (UnkV_AllTrue(_mm_cmplt_ps(_mm_setzero_ps(), gap))) {
        Unk_EvadeCapsulePair& pair = pCaps->m_pairs[pCaps->m_numPairs++];
        pair.m_a = 0;
        pair.m_b = 0;
    }
    return pCaps->m_numPairs != 0;
}

// @func 0x0015c7b0
// Largest overlap along the horizontal direction from pObj to target of the A capsules (ends
// measured from pObj and from target) over the B capsules, plus the margin; *pOut gets it
// (0 when a set is empty); true when it is positive.  `this` is not read.  No callers.
bool Unk_EvadeController::sub_015c7b0(NdGameObject* pObj, const Unk_Vec4& target, const Unk_EvadeCapsules* pCaps,
                                      float* pOut) const
{
    Unk_Vec4 toTarget = _mm_sub_ps(target.m, pObj->m_boundFrame.GetLocatorWs().m_pos.m);
    Unk_Vec4 objPos = pObj->m_boundFrame.GetLocatorWs().m_pos;
    __m128 best = _mm_setzero_ps();
    U32 numA = pCaps->m_numA;
    U32 numB = pCaps->m_numB;
    if (numA != 0 && numB != 0) {
        __m128 flat = _mm_blend_ps(_mm_setzero_ps(), toTarget.m, 5);
        __m128 dir = UnkV_NormalizeOr(flat, UnkV_Dot3(flat, flat), _mm_set_ss(1.0f));
        __m128 margin = pCaps->m_margin.m;
        __m128 t = target.m;
        for (U32 i = 0; i < numA; i++) {
            const Unk_EvadeCapsule& a = pCaps->m_a[i];
            __m128 extA = _mm_add_ps(_mm_max_ps(UnkV_Dot3(dir, _mm_sub_ps(a.m_p0.m, objPos.m)),
                                                UnkV_Dot3(dir, _mm_sub_ps(a.m_p1.m, t))),
                                     a.m_radius.m);
            for (U32 j = 0; j < numB; j++) {
                const Unk_EvadeCapsule& b = pCaps->m_b[j];
                __m128 extB = _mm_sub_ps(_mm_max_ps(UnkV_Dot3(dir, _mm_sub_ps(b.m_p0.m, objPos.m)),
                                                    UnkV_Dot3(dir, _mm_sub_ps(b.m_p1.m, t))),
                                         b.m_radius.m);
                __m128 overlap = _mm_add_ps(margin, _mm_sub_ps(extA, extB));
                if (UnkV_AllTrue(_mm_cmplt_ps(best, overlap)))
                    best = overlap;
            }
        }
    }
    float result = _mm_cvtss_f32(best);
    *pOut = result;
    return result > FLT_MIN;
}

// @func 0x0015c9f0
// Unless m_action18 runs (slot +0xd0), and only when b: play the collide gesture for the side of
// loc that pObj is on (sub_015cbe0) towards pObj's slot +0x7f0 vector.  True when played.
// No callers.
bool Unk_EvadeController::sub_015c9f0(const Locator* pLoc, NdGameObject* pObj, bool b)
{
    Unk_NavCharacter* pChar = GetCharacter();
    if (vf_d0())
        return false;
    if (!b)
        return false;
    U32 id = sub_015cbe0(*pLoc, pObj->m_boundFrame.GetLocatorWs().m_pos);
    Unk_GestureController* pGc = Unk_ProcessGestureController(Unk_NavCharProcess(pChar));
    if (!pGc)
        return false;
    Unk_Vec4 dir = Unk_ProcessVf7f0(pObj);
    Unk_GesturePlayParams params;
    params.field_00 = 0;
    params.field_0c = 0;
    params.field_1c = 0;
    params.field_1d = 0;
    params.field_20 = _mm_setr_ps(-1.0f, 0.0f, -1.0f, -1.0f);
    params.field_30 = -1.0f;
    params.field_38 = 0;
    params.field_18 = 8;
    Unk_GestureCtrlPlay(pGc, id, dir, &params);
    return true;
}

// @func 0x0015cbe0
// Collide gesture for pos in the space of loc (rotated by the quaternion formula): in front
// (z > -0.25) 0x9a2b3b1f right / 0xac8842b8 left, behind 0x035a3c75 right / 0x35f945d2 left
// (sides [I]: x > 0).  `this` is not read.
U32 Unk_EvadeController::sub_015cbe0(Locator loc, Unk_Vec4 pos) const
{
    __m128 q = loc.m_rot.m;
    __m128 v = _mm_sub_ps(pos.m, loc.m_pos.m);
    __m128 t = _mm_sub_ps(_mm_mul_ps(v, _mm_permute_ps(q, 9)), _mm_mul_ps(q, _mm_permute_ps(v, 9)));
    __m128 t9 = _mm_permute_ps(t, 9);
    __m128 u = _mm_sub_ps(_mm_permute_ps(_mm_mul_ps(q, t), 9), _mm_mul_ps(q, _mm_permute_ps(t9, 9)));
    __m128 s = _mm_add_ps(_mm_mul_ps(UnkV_Splat3(q), t9), _mm_permute_ps(u, 9));
    __m128 r = _mm_add_ps(v, _mm_add_ps(s, s));
    bool front = UnkV_AllTrue(_mm_cmplt_ps(_mm_set1_ps(-0.25f), UnkV_Splat2(r)));
    bool right = UnkV_AllTrue(_mm_cmplt_ps(_mm_setzero_ps(), UnkV_Splat0(r)));
    bool same = front == right;
    return front ? (same ? 0x9a2b3b1f : 0xac8842b8) : (same ? 0x35f945d2 : 0x035a3c75);
}

// @func 0x0015cca0
// For a player friendly to the character (faction table g_1645f10): nav blocker bit 16 =
// a || (!b && no collide gesture plays).  No callers (inlined into sub_015a4b0).
void Unk_EvadeController::sub_015cca0(NdGameObject* pPlayer, bool a, bool b)
{
    if (g_1645f10.sub_07ce520(pPlayer->field_178, Unk_NavCharGameObject(GetCharacter())->field_178)) {
        bool flag = a || (!b && !vf_b0(NULL));
        Unk_NavBlockerSetBit16(pPlayer->field_260, flag);
    }
}

// @func 0x0015cd30
// Slot +0xa8: field_60 and field_79 (in *pOut) when field_70 is pPlayer's user id (+0xa8),
// else zero and false.
Unk_Vec4 Unk_EvadeController::vf_a8(const Process* pPlayer, bool* pOut) const
{
    *pOut = false;
    __m128 result = _mm_setzero_ps();
    if (pPlayer->field_a8 == field_70) {
        *pOut = field_79;
        result = field_60.m;
    }
    return result;
}

// @func 0x0015cd70 sym=_ZN19Unk_EvadeControllerD0Ev
// @func 0x0015cd60 sym=_ZN19Unk_EvadeControllerD2Ev
// Destructor: nothing of its own (D0 0x15cd70 frees the object).
Unk_EvadeController::~Unk_EvadeController()
{
}

// @func 0x0015cd80
// Slot +0x90: set field_7a.
void Unk_EvadeController::vf_90(bool b)
{
    field_7a = b;
}

// @func 0x0015cd90
// Slot +0x98: field_7a.
bool Unk_EvadeController::vf_98() const
{
    return field_7a;
}

// @func 0x0015cda0
// Slot +0xb8: set field_7b.
void Unk_EvadeController::vf_b8(bool b)
{
    field_7b = b;
}

// @func 0x0015cdb0
// Slot +0xc0: field_7b.
bool Unk_EvadeController::vf_c0() const
{
    return field_7b;
}

// @func 0x0015cdc0
// Slot +0xd8: field_70.
U32 Unk_EvadeController::vf_d8() const
{
    return field_70;
}

// @func 0x0015cdd0
// Slot +0xe0: field_60.
Unk_Vec4 Unk_EvadeController::vf_e0() const
{
    return field_60;
}
