// t1ps4/src/game/ai/behavior/behavior-interact-env-utils.cpp (TU 151, 0x11e160..0x121fe1,
// 23 functions; 23 reconstructed here).  Reconstruction by o55-gbeh-2 and pending3.  Path from the assert
// file string of 0x11fbb0 ('AddToNavPolyList', '*numOut <= maxNum').
//
// Helpers of BehaviorInteractWithEnvMove (behavior-interact-env-move.cpp, TU 154; declared in
// unk/behavior.h): its event handler (vtable slot +0x30) and empty slot +0x48 are emitted here,
// with path / action-pack / player-approach helpers its states call.  The inlined path-waypoints.h
// accessor GetWaypointCount carries the file string '../../shared/src\\gamelib/gameplay/nav/
// path-waypoints.h' (line 0x26).
//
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

// Q14: the same two helpers with the swapped-pair add order (callers whose final vaddps has its
// operands commuted).
static inline __m128 SafeNormalizeP(__m128 v)
{
    return UnkV_NormalizeOr(v, UnkV_Dot3P(v, v), _mm_setzero_ps());
}
static inline float HSum3fP(__m128 m) { return _mm_cvtss_f32(UnkV_HSum3P(m)); }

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
    __m128 dir = SafeNormalizeP(_mm_sub_ps(vb, va));
    __m128 vp = p.m;
    __m128 proj = _mm_add_ps(va, _mm_mul_ps(dir, UnkV_Dot3P(dir, _mm_sub_ps(vp, va))));
    __m128 d = _mm_sub_ps(vp, proj);
    if (HSum3fP(_mm_mul_ps(d, d)) > radius * radius)
        return false;
    float t0 = HSum3fP(_mm_mul_ps(dir, _mm_sub_ps(proj, va)));
    float t1 = HSum3fP(_mm_mul_ps(dir, _mm_sub_ps(vb, proj)));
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
    Locator loc = Unk_NpcLocatable(pNpc)->m_boundFrame.GetLocatorWs();
    Unk_Vec4 npcPos = loc.m_pos;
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

#include "unk/ai-coordinator.h"

template<class T> static T& envField(const void* p, int off)
{
    return *(T*)((U8*)p + off);
}
static float envDistance(__m128 v)
{
    return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(v,v)));
}
static __m128 envCross(__m128 a, __m128 b)
{
    return _mm_permute_ps(a*_mm_permute_ps(b,9)-b*_mm_permute_ps(a,9),9);
}
static bool inCorner(__m128 point, __m128 a, __m128 b, __m128 c)
{
    auto sameSide = [&](const __m128 x, const __m128 y, const __m128 z) {
        return HSum3f(envCross(point-x,y-x) * envCross(z-x,y-x)) > 0;
    };
    return sameSide(a,b,c) && sameSide(b,c,a) && sameSide(c,a,b);
}

// @func 0x0011ec80
// Test the path corridor, including the two triangles spanning adjacent
// segment normals. Leave the last half metre clear at the destination.
bool sub_011ec80(const Unk_Vec4* pos, const Unk_PathWaypoints* path, float radius)
{
    for (I32 i = 0; i < (I32)GetWaypointCount(path)-1; ++i) {
        auto a = path->m_points[i].m;
        auto b = path->m_points[i+1].m;
        auto dir = SafeNormalize(b-a);
        if (i == (I32)GetWaypointCount(path)-2) {
            if (envDistance(b-a) < .5f)
                continue;
            b -= dir * _mm_set1_ps(.5f);
        }
        auto axis = SafeNormalize(b-a);
        auto p = pos->m;
        auto proj = a + axis * UnkV_Dot3(p-a,axis);
        if (HSum3f((p-proj)*(p-proj)) <= radius*radius &&
            HSum3f(axis*(b-proj)) >= 0 && HSum3f(axis*(proj-a)) >= 0)
            return true;
        if (i < (I32)GetWaypointCount(path)-2) {
            auto next = SafeNormalize(path->m_points[i+2].m-b);
            auto up = _mm_setr_ps(0,1,0,0);
            auto left = envCross(dir,up)*_mm_set1_ps(radius);
            auto right = envCross(next,up)*_mm_set1_ps(radius);
            if (inCorner(p,b+left,b+right,b) || inCorner(p,b-left,b-right,b))
                return true;
        }
    }
    return false;
}

// @func 0x0011f480
bool sub_011f480(const BehaviorInteractWithEnvMove* self, Unk_Npc* n, float radius)
{
    auto nav = envField<void*>(n,0x600);
    auto path = &envField<Unk_PathWaypoints>(nav,0x440);
    if (!(envField<U8>(nav,0x3d0)&0x40) || GetWaypointCount(path) > 4)
        return false;
    auto planner = envField<Unk_SearchPathPlanner*>(envField<void*>(n,0xf40),0x120);
    if (!planner || !sub_0220ad0(planner) || envField<U32>(planner,0x1324) != 2)
        return false;
    auto goal = self->field_b0.m;
    auto delta = envField<__m128>(n,0x110)-goal;
    if (!(HSum3f(delta*delta) < radius*radius))
        return false;
    auto count = GetWaypointCount(path);
    if (!count)
        return false;
    auto d = path->m_points[count-1].m-goal;
    return d[0]*d[0] + d[2]*d[2] < .01f && __builtin_fabsf(d[1]) < 1;
}

// @func 0x0011f6d0
bool BehaviorInteractWithEnvMove::sub_011f6d0(Unk_Npc* n, float radius)
{
    if (!field_168_5 && (field_168_1 || field_168_2 || !field_168_6))
        return false;
    auto child = m_pChildBehavior;
    if (!child)
        return false;
    if (child->m_typeId != 0xba209099 &&
        (child->m_typeId != 0x42d0857 || sub_0126600((BehaviorCornerCheck*)child)))
        return false;
    return sub_011f480(this,n,radius);
}

Unk_NavControl* sub_08693c0(const Unk_NavCharacter*);
bool sub_089ffa0(Unk_NavControl*, const Locator&, Process*, const Unk_Vec4&,
                 const Unk_Vec4&, Unk_NavId, Unk_NavId, Unk_PathFindResults*);

// @func 0x0011fa10
bool sub_011fa10(Unk_Npc* n, const Unk_Vec4* goal, Unk_EnvMoveCandidates* out,
                 I32* count, I32 cap, void* excluded, bool flag)
{
    auto ctrl = sub_08693c0((Unk_NavCharacter*)n);
    auto pos = envField<Unk_Vec4>(n,0x110);
    Unk_PathFindResults result;
    __builtin_memset(&result,0,sizeof(result));
    result.field_410 = -1;
    result.field_444 = 3.40282347e+38f;
    auto parent = Unk_NpcLocatable(n)->m_boundFrame.GetParentSpace();
    auto start = envField<Unk_NavId>(ctrl,8);
    NavPolyHandle end(nullptr);
    auto path = (const Unk_PathWaypoints*)&result;
    return sub_089ffa0(ctrl,*parent,(Process*)n,pos,*goal,start,end.m_id,&result) &&
           GetWaypointCount(path) >= 2 && sub_011fbb0(n,path,out,count,cap,excluded,flag,0);
}

struct Unk_EnvAnalyzer;
const Unk_EnvAnalyzer* sub_00c2c50(Unk_Npc*);
bool envClear(const Unk_EnvAnalyzer*,const Unk_Vec4&,float)
    asm("_ZNK15Unk_EnvAnalyzer11sub_02196b0ERK8Unk_Vec4f");
bool sub_01dcef0(Unk_SearchCoordGroup*,const Unk_Vec4*,float,float,float);

// @func 0x001217a0
bool sub_01217a0(Unk_Npc* n, const Unk_PathWaypoints* path, const Unk_Vec4* point,
                 I32* reason, float radius)
{
    auto reject = [&](int code) { *reason = code; return false; };
    auto start = envField<Unk_Vec4>(n,0x110);
    auto& frame = Unk_NpcLocatable(n)->m_boundFrame;
    auto parent = frame.GetParentSpace();
    if (HSum3f(point[1].m*point[1].m) < .01f)
        return reject(9);
    Unk_Vec4 goal(UnkQ_InvRotate(parent->m_rot.m,point->m-parent->m_pos.m));
    float dist = envDistance(goal.m-start.m);
    if (dist < 2)
        return reject(7);
    if (dist > 12)
        return reject(8);
    auto group = Unk_NpcSearchCoordGroup(n);
    if (group) {
        if (sub_01dcef0(group,point,40,2,1))
            return reject(4);
    } else {
        auto knowledge = envField<Unk_SearchKnowledge*>(envField<void*>(n,0xf40),0x118);
        if (sub_0229cb0(knowledge,point,40,2,1))
            return reject(3);
    }
    if (auto analyzer = sub_00c2c50(n)) {
        auto v = point->m-frame.GetLocatorWs().m_pos.m;
        Unk_Vec4 dir(SafeNormalize(v));
        if (!envClear(analyzer,dir,envDistance(v)))
            return reject(6);
        if (group && sub_01dcf80(group,(Character*)n,point))
            return reject(5);
    }
    if (!sub_011ec80(&goal,path,radius))
        return reject(2);
    return sub_08693c0((Unk_NavCharacter*)n)->sub_089f670(start,goal) || reject(1);
}

static float segmentDistance(__m128 point, __m128 a, __m128 b, __m128 axis)
{
    float along = HSum3f((a-point)*axis);
    float d = envDistance(a-point);
    if (along > 0)
        return d;
    if (HSum3f((b-point)*axis) < 0)
        return envDistance(b-point);
    return __builtin_sqrtf(__builtin_fmaxf(0,d*d-along*along));
}

// @func 0x00121ae0
I32 sub_0121ae0(Unk_Npc* n, const Unk_Vec4* a, const Unk_Vec4* b, const Unk_PathWaypoints* path)
{
    if (GetWaypointCount(path) < 2)
        return 0;
    auto parent = Unk_NpcLocatable(n)->m_boundFrame.GetParentSpace();
    auto first = UnkQ_InvRotate(parent->m_rot.m,a->m-parent->m_pos.m);
    auto second = UnkQ_InvRotate(parent->m_rot.m,b->m-parent->m_pos.m);
    float d1 = 3.40282347e+38f, d2 = d1;
    for (U32 i=0; i+1<GetWaypointCount(path); ++i) {
        auto x = path->m_points[i].m;
        auto y = path->m_points[i+1].m;
        auto axis = SafeNormalize(y-x);
        d1 = __builtin_fminf(segmentDistance(first,x,y,axis),d1);
        d2 = __builtin_fminf(segmentDistance(second,x,y,axis),d2);
    }
    return d1 < d2 ? -1 : d1 > d2;
}

#include "unk/ai-controller.h"
#include "unk/anim-layer.h"
#include "unk/gamelib-script.h"

float sub_1085fb0(float,I32,I32);
void sub_00c3270(const Unk_Vec4*,const Unk_Vec4*,Unk_Vec4*,I32*,I32,float);
void sub_07d3810(U8*);
Unk_Vec4 sub_08a6f30(const Unk_CoverActionPack*);
Unk_Vec4 sub_08a7490(const Unk_CoverActionPack*);

struct EnvRejections {
    U32 handles[16];
    I32 reasons[16];
    I32 count;

    void add(Unk_ActionPack* pack, I32 reason)
    {
        for (int i=0; i<count; ++i)
            if (sub_0898540(&handles[i]) == pack)
                return;
        if (count < 16) {
            sub_0898520(&handles[count],pack);
            reasons[count++] = reason;
        }
    }
};

// The NavPolyHandle constructor takes a polygon and resolves it immediately.
// These lists start with zero ids and are populated by the nav control.
static void AddToNavPolyList(Unk_NavId* out, int& count, const Unk_NavId* ids, int num)
{
    for (int i=0; i<num && count<64; ++i) {
        int j = 0;
        while (j<count && __builtin_memcmp(&out[j],&ids[i],8))
            ++j;
        if (j == count)
            out[count++] = ids[i];
    }
    RECON_ASSERT(count <= 64, "*numOut <= maxNum",
        "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/behavior/behavior-interact-env-utils.cpp",
        "AddToNavPolyList",0x261);
}

// @func 0x0011fbb0 sym=_Z11sub_011fbb0P7Unk_NpcPK17Unk_PathWaypointsP21Unk_EnvMoveCandidatesPiiPvii
// Sample each segment for reachable action packs. Each pack gets at most one
// attempt, even if the animation or navigation tests below fail.
bool sub_011fbb0(Unk_Npc* n, const Unk_PathWaypoints* path, Unk_EnvMoveCandidates* out,
                 I32* count, I32 capacity, void* rejected, I32 ignoreSearch, I32)
{
    auto nav = sub_08693c0((Unk_NavCharacter*)n);
    auto controllers = envField<void*>(n,0x610);
    if (!controllers)
        return false;
    auto corner = envField<Unk_CornerController*>(envField<void*>(controllers,8),0x80);
    if (!corner)
        return false;
    auto parent = Unk_NpcLocatable(n)->m_boundFrame.GetParentSpace();
    auto origin = envField<Unk_Vec4>(n,0x110);
    auto facing = QuatAxisZ(envField<__m128>(n,0x120));
    float cone = sub_1085fb0(.785398f,1,0);
    *count = 0;
    U32 seen[64];
    __builtin_memset(seen,0xff,sizeof(seen));
    int seenCount = 0;
    auto group = Unk_NpcSearchCoordGroup(n);
    auto knowledge = envField<Unk_SearchKnowledge*>(envField<void*>(n,0xf40),0x118);
    alignas(16) U8 moveStorage[sizeof(Unk_NavCharMoveRecord)];
    sub_07d3810(moveStorage);
    auto move = (Unk_NavCharMoveRecord*)moveStorage;
    corner->sub_0195970(move);
    float travelled = 0;
    auto& radius = envField<float>(g_15761d0,0x1dc);
    for (int i=0; i<(int)GetWaypointCount(path)-1; ++i) {
        auto a = path->m_points[i];
        auto b = path->m_points[i+1];
        Unk_Vec4 samples[8];
        int sampleCount = 0;
        sub_00c3270(&a,&b,samples,&sampleCount,8,.75f*radius);
        if (sampleCount <= 0)
            continue;
        Unk_NavId ids[64] = {};
        int num = 0;
        for (int j=0; j<sampleCount && num<64; ++j) {
            Unk_NavId nearby[16] = {};
            int found = nav->sub_089f110(samples[j],(NavPolyHandle*)nearby,16,radius);
            AddToNavPolyList(ids,num,nearby,found);
        }
        Unk_ApSegmentParams params = {};
        params.m_typeMask = 1;
        params.m_offsetY = envField<float>(nav,0x24);
        params.m_start = a;
        params.m_end = b;
        params.m_distToSegment = radius;
        params.m_skipBeforeStart = 1;
        Unk_ActionPack* packs[64];
        U32 total = FindReachableActionPacksFromPolysAlongSegment(packs,64,(NavPolyHandle*)ids,num,params);
        for (U32 j=0; j<total; ++j) {
            auto pack = packs[j];
            if (envField<U32>(pack,0xc4) == 4)
                continue;
            int k = 0;
            while (k<seenCount && sub_0898540(&seen[k]) != pack)
                ++k;
            if (k < seenCount)
                continue;
            if (seenCount < 64)
                sub_0898520(&seen[seenCount++],pack);

            auto reject = [&](int why) {
                if (rejected)
                    ((EnvRejections*)rejected)->add(pack,why);
            };
            Unk_Vec4 point[2] = {envField<BoundFrame>(pack,0x20).GetLocatorWs().m_pos,sub_0898e60(pack)};
            if (!ignoreSearch) {
                if (group ? sub_01dcef0(group,point,40,1,1) : sub_0229cb0(knowledge,point,40,1,1)) {
                    reject(group ? 2 : 1);
                    continue;
                }
            }
            alignas(32) U8 storage[0x100];
            auto candidate = (Unk_MoveCandidate*)storage;
            sub_07d37c0(candidate);
            Unk_CornerEntryDef def = {};
            def.field_70 = _mm_setr_ps(0,0,0,1);
            envField<U32>(&def,0xa4) = 1;
            if (!sub_0195b40(corner,move,pack,false,candidate,&def)) {
                reject(3);
                continue;
            }
            auto entry = def.field_60;
            auto toWorld = [&](const Unk_Vec4& v) {
                return parent->m_pos.m + UnkQ_Rotate(parent->m_rot.m,v.m);
            };
            auto towards = SafeNormalize(toWorld(entry)-toWorld(a));
            if (!(HSum3f(towards * (_mm_setzero_ps()-sub_0898be0(pack).m)) > .3f)) {
                reject(4);
                continue;
            }
            float alignment = HSum3f(QuatAxisZ(def.field_70.m)*facing);
            float minimum = alignment > cone ? 1.f : alignment > -cone ? 1.5f : 2.f;
            auto delta = origin.m-entry.m;
            float sq = HSum3f(delta*delta);
            if (sq < minimum*minimum) {
                reject(12);
                continue;
            }
            if (sq > 100) {
                reject(13);
                continue;
            }
            if (!ignoreSearch && group && sub_01dcf80(group,(Character*)n,point)) {
                reject(11);
                continue;
            }
            if (!sub_011ec80(&entry,path,3)) {
                reject(5);
                continue;
            }

            Locator end;
            end.m_pos = _mm_setzero_ps();
            end.m_rot = _mm_setr_ps(0,0,0,1);
            auto anim = sub_07dcc00((NdGameObject*)n);
            auto phase = *envField<const float*>(def.m_pAnimSet,0x40);
            auto ref = def.m_apRef.GetLocatorWs();
            sub_09dcbd0(anim,def.m_animId,&ref,&end,false,phase);
            Unk_Vec4 exit(UnkQ_InvRotate(parent->m_rot.m,end.m_pos.m-parent->m_pos.m));
            if (!sub_011ec80(&exit,path,3)) {
                reject(6);
                continue;
            }
            if (!nav->sub_089f670(origin,entry)) {
                reject(7);
                continue;
            }
            if (!nav->sub_089f670(entry,exit)) {
                reject(8);
                continue;
            }
            Unk_Vec4 beyond(exit.m+SafeNormalize(exit.m-entry.m)*_mm_set1_ps(1.5f));
            if (!nav->sub_089f670(entry,beyond)) {
                reject(9);
                continue;
            }
            if (!nav->sub_089f670(exit,b)) {
                reject(10);
                continue;
            }
            U32 handle;
            sub_0898520(&handle,pack);
            auto cover = (const Unk_CoverActionPack*)pack;
            if (envDistance(sub_08a7490(cover).m) < .1f || envDistance(sub_08a6f30(cover).m) < .1f) {
                reject(14);
                continue;
            }
            if (!sub_0196010(corner,move,pack,candidate)) {
                reject(3);
                continue;
            }
            auto& accepted = out->m_entries[*count];
            accepted.m_hAp = handle;
            accepted.field_10 = entry;
            accepted.field_20 = a;
            if (++*count >= capacity)
                return *count > 0;
        }
        travelled += envDistance(b.m-a.m);
        if (travelled > 15)
            break;
    }
    return *count > 0;
}
