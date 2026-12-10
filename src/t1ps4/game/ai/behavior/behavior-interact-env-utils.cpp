// t1ps4/src/game/ai/behavior/behavior-interact-env-utils.cpp (TU 151, 0x11e160..0x121fe1,
// 23 functions; 16 reconstructed here).  Reconstruction by o55-gbeh-2.  Path from the assert
// file string of 0x11fbb0 ('AddToNavPolyList', '*numOut <= maxNum').
//
// Helpers of BehaviorInteractWithEnvMove (behavior-interact-env-move.cpp, TU 154; declared in
// unk/behavior.h): its event handler (vtable slot +0x30) and empty slot +0x48 are emitted here,
// with path / action-pack / player-approach helpers its states call.  The inlined path-waypoints.h
// accessor GetWaypointCount carries the file string '../../shared/src\\gamelib/gameplay/nav/
// path-waypoints.h' (line 0x26).
//
// Left out (released; large nav-mesh searches not reconstructed in this batch):
//   0x11ec80 (1685 bytes), 0x11f480 (482), 0x11f6d0 (819), 0x11fa10 (401), 0x11fbb0 (7148,
//   AddToNavPolyList), 0x1217a0 (820), 0x121ae0 (1244).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"
#include "unk/game-object.h"   // NdLocatableObject
#include "unk/nav.h"           // Unk_PathWaypoints, Unk_ActionPack, sub_0898e60
#include "unk/ndphys.h"        // _SimpleProbe, sub_0923d00
#include "unk/ndlib-util.h"    // BoxedValue::GetPointer, sub_0becf70
#include "unk/game-ai.h"       // sub_009c740, sub_049c950, sub_0869260, search knowledge
#include "unk/behavior.h"

#define PATH_WAYPOINTS_H_FILE "../../shared/src\\gamelib/gameplay/nav/path-waypoints.h"

static inline NdLocatableObject* Unk_NpcLocatable(Unk_Npc* pNpc) { return (NdLocatableObject*)(void*)pNpc; }

// path-waypoints.h GetWaypointCount (inlined, this TU's copy of the file string).
static inline U32 GetWaypointCount(const Unk_PathWaypoints* p)
{
    RECON_ASSERT(p->m_count >= 0 && p->m_count <= Unk_PathWaypoints::kMaxCount,
                 "m_count >= 0 && m_count <= kMaxCount", PATH_WAYPOINTS_H_FILE, "GetWaypointCount", 0x26);
    return (p->m_count >= 0 && p->m_count <= Unk_PathWaypoints::kMaxCount) ? p->m_count : 0;
}

// Z axis of a rotation quaternion (vector library, inlined).
static inline __m128 QuatAxisZ(__m128 q)
{
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 sq = _mm_mul_ps(q, q);
    __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 c = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 n = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat1(sq)));
    __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(a, n), c);
    v = _mm_add_ps(v, v);
    return _mm_add_ps(v, _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
}

// v / |v|, zero when |v|^2 <= 1e-30.
static inline __m128 SafeNormalize(__m128 v)
{
    return UnkV_NormalizeOr(v, UnkV_Dot3(v, v), _mm_setzero_ps());
}

static inline float HSum3f(__m128 m) { return _mm_cvtss_f32(UnkV_HSum3(m)); }

// @func 0x0011e160
// Returns 0.  No callers or references; return type UNRESOLVED.
U32 sub_011e160()
{
    return 0;
}

// @func 0x0011e170
// True when the child behaviour is a BehaviorCornerCheck (type id 0x42d0857) for which
// sub_0126600 holds.  Caller 0x127a20 (a TU 154 state, on m_pSelf).
bool BehaviorInteractWithEnvMove::sub_011e170()
{
    Behavior* pChild = m_pChildBehavior;
    if (pChild == NULL)
        return false;
    if (pChild->m_typeId != 0x42d0857)
        return false;
    return sub_0126600((const BehaviorCornerCheck*)pChild);
}

// @func 0x0011e1a0
// True when p lies within `radius` of the segment a..b and projects between its ends.  No
// callers or references.
bool sub_011e1a0(const Unk_Vec4& p, const Unk_Vec4& a, const Unk_Vec4& b, float radius)
{
    __m128 vb = b.m, va = a.m;
    __m128 dir = SafeNormalize(_mm_sub_ps(vb, va));
    __m128 vp = p.m;
    __m128 proj = _mm_add_ps(va, _mm_mul_ps(dir, UnkV_Dot3(dir, _mm_sub_ps(vp, va))));
    __m128 d = _mm_sub_ps(vp, proj);
    if (HSum3f(_mm_mul_ps(d, d)) > radius * radius)
        return false;
    float t0 = HSum3f(_mm_mul_ps(dir, _mm_sub_ps(proj, va)));
    float t1 = HSum3f(_mm_mul_ps(dir, _mm_sub_ps(vb, proj)));
    return !(t0 < 0.0f) & !(t1 < 0.0f);
}

// Probe result and filter blocks handed to _SimpleProbe (file-local overlays: only the zeroed
// members are known) [I].
struct Unk_SimpleProbeOut
{
    Unk_Vec4 field_00;   // +0x00 0
    Unk_Vec4 field_10;   // +0x10
    U64      field_20;   // +0x20 0
    float    field_28;   // +0x28 -1
    U32      field_2c;   // +0x2c
    U32      field_30[7];   // +0x30..+0x4c 0
    U32      field_4c;
    U32      field_50;   // +0x50 0
    U32      pad_54[3];
};
struct Unk_SimpleProbeFilter
{
    U64 field_00;        // +0x00 0x10001a (collision mask [I])
    U64 field_08[2];     // +0x08 0
    U32 field_18;        // +0x18 0
    U32 pad_1c;
    U64 field_20;        // +0x20 0
};

// @func 0x0011e2c0
// The player (the NPC's current target entity, if it is the player and slot 0x668 holds) is
// within 9 m, not moving away from the NPC's facing (below 5 m: dot < -0.3 fails when the
// player also faces it, dot < -0.2), and a 0.1 m probe from the NPC (raised 0.2) to the
// player is clear: *pOutDir = the NPC's facing, true.  Caller vf_60 (0x126bf0).
bool BehaviorInteractWithEnvMove::sub_011e2c0(Unk_Vec4* pOutDir)
{
    Unk_Npc* pNpc = m_pNpc;
    Unk_AiEntity* pEntity = sub_009c740(Unk_NpcAsCharacter(pNpc));
    if (pEntity == NULL)
        return false;
    Process* pProcess = Unk_ProcessFromHandle(pEntity->field_38.m_pRec, pEntity->field_38.m_id);
    NdLocatableObject* pPlayer = (NdLocatableObject*)sub_049c950(pProcess);
    if (pPlayer == NULL)
        return false;
    typedef bool (*FnSlot668)(NdLocatableObject*);
    if (!Unk_VirtualSlot<FnSlot668>(pPlayer, 0x668)(pPlayer))
        return false;

    BoundFrame* pPlayerFrame = &pPlayer->m_boundFrame;
    __m128 playerPos = pPlayerFrame->GetLocatorWs().m_pos.m;
    BoundFrame* pNpcFrame = &Unk_NpcLocatable(pNpc)->m_boundFrame;
    __m128 d = _mm_sub_ps(pNpcFrame->GetLocatorWs().m_pos.m, playerPos);
    float distSq = HSum3f(_mm_mul_ps(d, d));
    if (distSq > 81.0f)
        return false;

    __m128 npcFwd = QuatAxisZ(pNpcFrame->GetLocatorWs().m_rot.m);
    __m128 vel = SafeNormalize(((const Unk_Vec4*)((const U8*)pPlayer + 0x230))->m);   // +0x230 [V] velocity [I]
    __m128 playerRot = pPlayerFrame->GetLocatorWs().m_rot.m;
    float dot = HSum3f(_mm_mul_ps(npcFwd, vel));
    float facingLimit = distSq < 25.0f ? -0.2f : 0.0f;
    float movingLimit = distSq < 25.0f ? -0.3f : 0.0f;
    if (movingLimit > dot) {
        if (facingLimit > HSum3f(_mm_mul_ps(npcFwd, QuatAxisZ(playerRot))))
            return false;
    }

    Unk_SimpleProbeOut out;
    out.field_00 = _mm_setzero_ps();
    out.field_20 = 0;
    out.field_28 = -1.0f;
    for (int i = 0; i < 7; i++)
        out.field_30[i] = 0;
    out.field_4c = 0;
    out.field_50 = 0;
    sub_0923d00("", 0, "");
    Unk_Vec4 start(_mm_add_ps(pNpcFrame->GetLocatorWs().m_pos.m, _mm_setr_ps(0.0f, 0.2f, 0.0f, 0.2f)));
    __m128 target = pPlayerFrame->GetLocatorWs().m_pos.m;
    Unk_Vec4 dir(_mm_sub_ps(target, pNpcFrame->GetLocatorWs().m_pos.m));
    Unk_SimpleProbeFilter filter;
    filter.field_00 = 0x10001a;
    filter.field_08[0] = 0;
    filter.field_08[1] = 0;
    filter.field_18 = 0;
    filter.field_20 = 0;
    if (_SimpleProbe(&start, &dir, &out, &filter, 0.1f, false, 0, 0.0f) > 0.0f)
        return false;
    pOutDir->m = npcFwd;
    return true;
}

// @func 0x0011e730
// Event handler (vtable slot +0x30).  0xb1afc8fc: latch the locator in param 0 (+0x140) and
// the context clock frame, set bit 7.  0xc01b31af: a new path (param 0) -> sub_011e840.
// 0xc5c9e375: when param 0 is non-zero, param 1 is read as a pointer and dropped.
void BehaviorInteractWithEnvMove::vf_30(Unk_BehaviorRunner* pNpc, void* pRawEvent)
{
    Unk_Event* pEvent = (Unk_Event*)pRawEvent;
    switch (pEvent->m_message) {
    case 0xc5c9e375: {
        const Unk_BoxedValue* p0 = pEvent->m_numParams > 0 ? &pEvent->m_params[0] : &g_17697c0;
        if (sub_0becf70(Unk_AsBoxed(p0), 0) == 0)
            return;
        const Unk_BoxedValue* p1 = pEvent->m_numParams > 1 ? &pEvent->m_params[1] : &g_17697c0;
        Unk_AsBoxed(p1)->GetPointer();   // result unused [V tail call]
        return;
    }
    case 0xb1afc8fc: {
        field_168_7 = 1;
        const Unk_BoxedValue* p0 = pEvent->m_numParams > 0 ? &pEvent->m_params[0] : &g_17697c0;
        const Unk_Vec4* pLoc = (const Unk_Vec4*)Unk_AsBoxed(p0)->GetPointer();
        field_140 = pLoc[0];
        field_150 = pLoc[1];
        field_160 = GetContextProcess()->field_b0->m_frame;
        return;
    }
    case 0xc01b31af: {
        const Unk_BoxedValue* p0 = pEvent->m_numParams > 0 ? &pEvent->m_params[0] : &g_17697c0;
        sub_011e840((const Unk_PathWaypoints*)Unk_AsBoxed(p0)->GetPointer());
        return;
    }
    }
}

// @func 0x0011e830
// Empty; no callers or references.
void sub_011e830()
{
}

// @func 0x0011e840
// Take a new path (when bit 6 allows it and it has 2..64 points).  Without a latched
// locator (bit 7) and unless sub_0869260 holds, the path replaces the search knowledge's
// (+0xd30); when its first segment turns against the current one, bit 8 is set and
// field_174 = 1.  With a latched locator, the path is ignored once its end is within 0.5 m
// of the locator; otherwise it is taken unless its first segment points against the
// locator's facing (then the knowledge's path is cleared and bit 8 set).  Bit 7 is cleared.
void BehaviorInteractWithEnvMove::sub_011e840(const Unk_PathWaypoints* pPath)
{
    if (pPath == NULL || !field_168_6)
        return;
    // UNRESOLVED: the original range checks (count >= 2, then 1..64 without an assert) are
    // written as the equivalent conditions.
    if (pPath->m_count < 2 || pPath->m_count > Unk_PathWaypoints::kMaxCount)
        return;
    Unk_Npc* pNpc = m_pNpc;
    Unk_NpcLocatable(pNpc)->m_boundFrame.GetParentSpace();   // result unused [V]
    if (!field_168_7) {
        if (pPath->m_count < 1 || pPath->m_count > Unk_PathWaypoints::kMaxCount)
            return;
        if (sub_0869260((const Unk_NavCharacter*)(void*)pNpc))
            return;
        Unk_PathWaypoints* pCur = (Unk_PathWaypoints*)Unk_NpcSearchKnowledge(Unk_NpcAsCharacter(pNpc));
        pCur = (Unk_PathWaypoints*)((U8*)pCur + 0xd30);   // +0xd30 [V] the knowledge's path
        void* pAnim = *(void**)((U8*)pNpc + 0x610);
        typedef void (*FnSlot30)(void*);
        Unk_VirtualSlot<FnSlot30>(pAnim, 0x30)(pAnim);   // result unused [V]
        if (pCur->m_count >= 1 && pCur->m_count <= Unk_PathWaypoints::kMaxCount) {
            __m128 curDir = SafeNormalize(_mm_sub_ps(pCur->m_points[1].m, pCur->m_points[0].m));
            __m128 newDir = SafeNormalize(_mm_sub_ps(pPath->m_points[1].m, pPath->m_points[0].m));
            if (HSum3f(_mm_mul_ps(curDir, newDir)) < 0.0f) {
                field_168_8 = 1;
                field_174 = 1.0f;
            }
        }
        *pCur = *pPath;
        return;
    }

    Unk_PathWaypoints* pCur = (Unk_PathWaypoints*)((U8*)Unk_NpcSearchKnowledge(Unk_NpcAsCharacter(pNpc)) + 0xd30);
    __m128 locPos = field_140.m;
    __m128 locRot = field_150.m;
    __m128 seg = _mm_sub_ps(pPath->m_points[1].m, pPath->m_points[0].m);
    __m128 d = _mm_sub_ps(pPath->m_points[GetWaypointCount(pPath) - 1].m, locPos);
    if (!(0.25f > HSum3f(_mm_mul_ps(d, d)))) {
        __m128 dot = UnkV_Dot3(SafeNormalize(seg), QuatAxisZ(locRot));
        dot = _mm_max_ps(_mm_min_ps(dot, _mm_set1_ps(1.0f)), _mm_set1_ps(-1.0f));
        if (_mm_cvtss_f32(dot) < 0.0f) {
            field_168_8 = 1;
            field_174 = 1.0f;
            pCur->m_count = 0;
            field_168_7 = 0;
            return;
        }
        *pCur = *pPath;
    }
    field_168_7 = 0;
}

// @func 0x0011f320
// Empty; no callers or references.
void sub_011f320()
{
}

// @func 0x0011f330
// Hand the action pack's position and facing, and the NPC's position, to the search
// knowledge (sub_0229a60).  `this` is unused.  Caller 0x1278c0.
void BehaviorInteractWithEnvMove::sub_011f330(Unk_Npc* pNpc, const Unk_ActionPack* pAp)
{
    Unk_Vec4 posDir[2];
    posDir[0] = Unk_Vec4(_mm_setzero_ps());
    posDir[0] = ((BoundFrame*)&pAp->m_frame)->GetLocatorWs().m_pos;
    posDir[1] = sub_0898e60(pAp);
    Unk_SearchKnowledge* pSk = Unk_NpcSearchKnowledge(Unk_NpcAsCharacter(pNpc));
    Unk_Vec4 npcPos = Unk_NpcLocatable(pNpc)->m_boundFrame.GetLocatorWs().m_pos;
    sub_0229a60(pSk, posDir, &npcPos);
}

// @func 0x0011f3c0
// pOut[0] = the action pack's world position, pOut[1] = its facing (sub_0898e60).
void sub_011f3c0(const Unk_ActionPack* pAp, Unk_Vec4* pOut)
{
    pOut[0] = ((BoundFrame*)&pAp->m_frame)->GetLocatorWs().m_pos;
    pOut[1] = sub_0898e60(pAp);
}

// @func 0x0011f410
// sub_0229a60 with a given {position, direction} and the NPC's position.  `this` unused; no
// callers (class INFERRED from 0x11f330).
void BehaviorInteractWithEnvMove::sub_011f410(Unk_Npc* pNpc, const Unk_Vec4* pPosDir)
{
    Unk_SearchKnowledge* pSk = Unk_NpcSearchKnowledge(Unk_NpcAsCharacter(pNpc));
    Unk_Vec4 npcPos = Unk_NpcLocatable(pNpc)->m_boundFrame.GetLocatorWs().m_pos;
    sub_0229a60(pSk, pPosDir, &npcPos);
}

// @func 0x0011f460
// Clears +0x180 of the object at +0x120.  Caller vf_50 (0x126cb0).
void BehaviorInteractWithEnvMove::sub_011f460()
{
    if (U8* p = field_120)
        *(U32*)(p + 0x180) = 0;
}

// @func 0x0011f670
// a and b are within 0.1 m in XZ and 1 m in Y.  `this` unused.  Caller 0x127e70.
bool BehaviorInteractWithEnvMove::sub_011f670(const Unk_Vec4* pA, const Unk_Vec4* pB) const
{
    __m128 a = pA->m, b = pB->m;
    __m128 d = _mm_sub_ps(a, b);
    float dy = _mm_cvtss_f32(_mm_movehdup_ps(a)) - _mm_cvtss_f32(_mm_movehdup_ps(b));
    dy = _mm_cvtss_f32(_mm_and_ps(_mm_set_ss(dy), _mm_castsi128_ps(_mm_set1_epi32(0x7fffffff))));
    __m128 sq = _mm_mul_ps(d, d);
    float xz = _mm_cvtss_f32(_mm_add_ps(UnkV_Splat0(sq), UnkV_Splat2(sq)));
    return (0.01f > xz) & (1.0f > dy);
}

// @func 0x00121fc0
// Empty; no callers or references.
void sub_0121fc0()
{
}

// @func 0x00121fd0
// Empty; no callers or references.
void sub_0121fd0()
{
}

// @func 0x00121fe0
// Vtable slot +0x48 of BehaviorInteractWithEnvMove: empty.
void BehaviorInteractWithEnvMove::vf_48()
{
}
