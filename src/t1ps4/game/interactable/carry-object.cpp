// t1ps4/src/game/interactable/carry-object.cpp (TU 356, 0x2c1ad0..0x2cce28, 138 functions).
// Reconstruction by play-5.  Path from the assert strings.
//
// CarryObject (type record g_158b818, vtable 0x14a1ab0, 0xde0 bytes, parent NdRigidBodyObject;
// class declarations in unk/game-interactable.h): an object a player or an NPC carries and drops
// or throws: bricks and bottles of the network game, crates, and the ladder / plank pair whose
// code is in carry-object-ladder-plank-utils.cpp (TU 358).  Its settings come from a DC record
// (spawn key 0xd56e2826) with the grab joints, the offset in the hand, the throw direction and
// the explosion.  States: Active (at rest), Carried, PhysicsMove (falling, streams its locator
// in network games), NetMove (follows a remote locator), NpcCarry, ProbeForLean and
// ProbeForPlaceAcrossGap (ladder / plank placement with ray probes).
//
// Names with image evidence: CarryObject and its states (type / state records), Init,
// GetGrabPointsLs, GetBestGrabLocatorWs, GetThrowVector, GetBaseCost, GetInteractThresholds,
// GetHudIcon, GetInteractionRadius, DrawInteractHudIcon, RequestInteract, GetGrabPoints,
// OnInteract, OnAddContact, DetermineAvailability (assert function names).
#include <stddef.h>
#include <stdint.h>
#include <math.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/game-interactable.h"  // CarryObject
#include "unk/game-ai.h"            // GetPlayer, sub_049c950, sub_0104ae0, g_15dee08, g_158b818
#include "unk/game-net.h"
#include "unk/game-player.h"
#include "unk/game-explosion.h"
#include "unk/game-hud.h"           // sub_06127b0
#include "unk/game-weapon.h"        // sub_06b6d70
#include "unk/camera.h"             // sub_074a020, sub_0748160
#include "unk/anim-layer.h"         // joint cache, attach points
#include "unk/nav.h"
#include "unk/ndphys.h"
#include "unk/level.h"
#include "unk/render.h"             // sub_0cd1360
#include "unk/region.h"
#include "unk/sce-net.h"
#include "unk/gamelib-script.h"
#include "unk/job.h"
#include "unk/ndlib-io.h"           // sub_00fad40
#include "unk/msg.h"
#include "unk/startup.h"            // g_1524a70

void* operator new(size_t size);
void* operator new[](size_t size);
void  operator delete(void* p) noexcept;
void  operator delete[](void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

#define CARRY_OBJECT_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/interactable/carry-object.cpp"

enum { kMaxGrabJoints = 16 };   // [N assert 'maxPoints <= kMaxGrabJoints']

// Type record "CarryObject".  unk/game-ai.h declares it as U8[].
alignas(8) U8   g_158b818[sizeof(Unk_TypeRecord)];
Unk_StateRecord g_158b8c0;   // CarryObject "Active", priority 6
Unk_StateRecord g_158b8e0;   // "Carried", 5
Unk_StateRecord g_158b900;   // "PhysicsMove", 4
Unk_StateRecord g_158b920;   // "NetMove", 4
Unk_StateRecord g_158b940;   // "NpcCarry", 4
Unk_StateRecord g_158b960;   // "ProbeForLean", 4
Unk_StateRecord g_158b980;   // "ProbeForPlaceAcrossGap", 4

// ---------------------------------------------------------------------------
// Inlined helpers.
// ---------------------------------------------------------------------------
static inline CarryObject* Unk_ToCarryObject(const void* p)
{
    if (p && Unk_TypeRecordIsA(((const Process*)p)->field_38, g_158b818))
        return (CarryObject*)p;
    return NULL;
}

// The DC record (assert 'get' in sub_00fad40).
static inline const Unk_CarryObjectDef* Unk_Def(CarryObject* p)
{
    return (const Unk_CarryObjectDef*)sub_00fad40(&p->m_pDef);
}

static inline bool Unk_IsLadder(CarryObject* p) { return (U8)p->vf_3e0() != 0; }
static inline bool Unk_IsPlank(CarryObject* p)  { return (U8)p->vf_3e8() != 0; }
static inline bool Unk_IsLadderOrPlank(CarryObject* p) { return Unk_IsLadder(p) || Unk_IsPlank(p); }

// The interact control as its base class: the original calls its slots through the vtable.
static inline NdInteractControl* Unk_Ctrl(CarryObject* p) { return &p->m_interactCtrl; }
static inline Process* Unk_FromPair(const Unk_HandlePair& h) { return Unk_ProcessFromHandle((const Unk_ProcessHandle&)h); }
static inline Unk_Vec4 Unk_PositionWs(NdLocatableObject* p) { return p->m_boundFrame.GetLocatorWs().m_pos; }
static inline I32 Unk_PlayerScreen(const Process* pPlayer) { return *(const I32*)((const U8*)pPlayer + 0x27d4); }   // [V] screen index

// Rotation axes of a quaternion.  The w lanes are what the unpack sequence leaves there.
static inline __m128 Unk_AxisX(__m128 q)
{
    const __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    const __m128 s = _mm_mul_ps(q, q);
    const __m128 a = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat2(s), UnkV_Splat1(s)));
    const __m128 t = _mm_unpackhi_ps(_mm_unpackhi_ps(a, _mm_sub_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y))),
                                     _mm_add_ps(_mm_mul_ps(w, z), _mm_mul_ps(x, y)));
    return _mm_add_ps(_mm_add_ps(t, t), _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f));
}
static inline __m128 Unk_AxisY(__m128 q)
{
    const __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    const __m128 s = _mm_mul_ps(q, q);
    const __m128 b = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(s), UnkV_Splat2(s)));
    const __m128 t = _mm_unpackhi_ps(_mm_unpackhi_ps(_mm_sub_ps(_mm_mul_ps(x, y), _mm_mul_ps(w, z)),
                                                     _mm_add_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x))), b);
    return _mm_add_ps(_mm_add_ps(t, t), _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
}
static inline __m128 Unk_AxisZ(__m128 q)
{
    const __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    const __m128 s = _mm_mul_ps(q, q);
    const __m128 c = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(s), UnkV_Splat1(s)));
    const __m128 t = _mm_unpackhi_ps(_mm_unpackhi_ps(_mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y)), c),
                                     _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x)));
    return _mm_add_ps(_mm_add_ps(t, t), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
}
static inline float Unk_Dot3f(__m128 a, __m128 b) { return _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(a, b))); }
static inline __m128 Unk_DistSqXZ(__m128 d)   // x^2 + z^2, splatted
{
    d = _mm_mul_ps(d, d);
    return _mm_add_ps(UnkV_Splat0(d), UnkV_Splat2(d));
}
static inline float Unk_LaneY(__m128 v) { return _mm_cvtss_f32(_mm_movehdup_ps(v)); }
// v with y replaced (the w lane becomes y too, as in the original shuffle).
static inline __m128 Unk_SetY(__m128 v, float y)
{
    const __m128 s = _mm_permute_ps(_mm_set_ss(y), 4);
    const __m128 t = _mm_shuffle_ps(v, s, 0xe8);
    return _mm_shuffle_ps(t, t, 0xd8);
}
static inline __m128 Unk_NormalizeQuat(__m128 q)
{
    return UnkV_NormalizeOr(q, UnkV_Dot4(q, q), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
}
static inline __m128 Unk_NormalizeDir(__m128 v, __m128 fallback)
{
    return UnkV_NormalizeOr(v, UnkV_Dot3(v, v), fallback);
}

// Typed calls of spawn-info getter slots +0x08 / +0x10 / +0x18 / +0x20.
static inline bool Unk_InfoGetBool(Unk_ProcessSpawnInfo* p, StringId32 key, const bool* pDef)
{
    typedef bool (*Fn)(Unk_ProcessSpawnInfo*, StringId32, const bool*);
    return ((Fn)(*(void***)p)[1])(p, key, pDef);
}
static inline I32 Unk_InfoGetI32(Unk_ProcessSpawnInfo* p, StringId32 key, const I32* pDef)
{
    typedef I32 (*Fn)(Unk_ProcessSpawnInfo*, StringId32, const I32*);
    return ((Fn)(*(void***)p)[2])(p, key, pDef);
}
static inline float Unk_InfoGetF32(Unk_ProcessSpawnInfo* p, StringId32 key, const float* pDef)
{
    typedef float (*Fn)(Unk_ProcessSpawnInfo*, StringId32, const float*);
    return ((Fn)(*(void***)p)[3])(p, key, pDef);
}
static inline U32 Unk_InfoGetU32(Unk_ProcessSpawnInfo* p, StringId32 key, const U32* pDef)
{
    typedef U32 (*Fn)(Unk_ProcessSpawnInfo*, StringId32, const U32*);
    return ((Fn)(*(void***)p)[4])(p, key, pDef);
}

// Attach point of the hand for this kind of object (DC flag 0x40).
static inline StringId32 Unk_HandPointId(CarryObject* p)
{
    return !(Unk_Def(p)->m_flags & 0x40) ? 0x61a48e01 : 0xe446a2ce;
}

// ---------------------------------------------------------------------------

// @func 0x002c1ad0
CarryObject* sub_02c1ad0(Process* p)
{
    CarryObject* pResult = NULL;
    if (p != NULL && Unk_TypeRecordIsA(p->field_38, g_158b818))
        pResult = (CarryObject*)p;
    return pResult;
}

// @func 0x002c1b10
const CarryObject* sub_02c1b10(const Process* p)
{
    const CarryObject* pResult = NULL;
    if (p != NULL && Unk_TypeRecordIsA(p->field_38, g_158b818))
        pResult = (const CarryObject*)p;
    return pResult;
}

// @func 0x002c1b50
// INFERRED role: launch velocity for a throw from *pFrom to *pTo.  kind 0: `speed`, starting from
// the camera pitch plus 20 degrees; kind 1: 25 m/s, flat; otherwise 25 m/s and 45 degrees.  The
// angle is raised to the line of sight plus 20 degrees and limited by the ballistic solutions;
// the direction leads the target by its velocity.
Unk_Vec4 sub_02c1b50(const Unk_Vec4* pFrom, const Unk_Vec4* pTo, const Unk_Vec4* pTargetVel, I32 kind, float speed)
{
    float angle;
    if (kind == 1) {
        angle = 0.0f;
        speed = 25.0f;
    } else if (kind == 0) {
        const __m128 q = sub_074a020(0).m_rot.m;
        const __m128 s = _mm_sub_ps(_mm_mul_ps(UnkV_Splat1(q), UnkV_Splat2(q)), _mm_mul_ps(UnkV_Splat3(q), UnkV_Splat0(q)));
        const float v = _mm_cvtss_f32(s);
        angle = (asinf(v + v + 0.0f) * 57.295780181884766f + 20.0f) * 0.01745329238474369f;
    } else {
        sub_0104ae0(-4.0f, 4.0f);   // both random offsets are computed and dropped [V 0x2c1c16, 0x2c1c2b]
        sub_0104ae0(-4.0f, 4.0f);
        angle = 0.7853981852531433f;
        speed = 25.0f;
    }

    const __m128 d = _mm_sub_ps(pTo->m, pFrom->m);
    const float dist = _mm_cvtss_f32(UnkV_SafeSqrt(Unk_DistSqXZ(d)));
    const float dy = Unk_LaneY(d);
    const float sight = atanf(dy / dist) + 0.3490658402442932f;
    const float g = 9.800000190734863f;
    const float gd = dist * g;
    angle = angle > sight ? angle : sight;
    const float v2 = speed * speed;
    const float disc = v2 * v2 - (v2 * (dy + dy) + dist * gd) * g;
    if (disc >= 0.0f) {
        const float root = sqrtf(disc);
        const float a = atanf((v2 + root) / gd);
        const float b = atanf((v2 - root) / gd);
        const float lim = a < b ? a : b;
        angle = angle < lim ? angle : lim;
    }

    // Time of flight t of |d + vel t| = speed * cos(angle) * t in the horizontal plane.
    const __m128 vel = _mm_blend_ps(_mm_setzero_ps(), pTargetVel->m, 5);
    const __m128 dh = _mm_blend_ps(_mm_setzero_ps(), d, 5);
    const float vh = speed * cosf(angle);
    const float b = Unk_Dot3f(dh, vel) * -2.0f;
    const float a = Unk_Dot3f(vel, vel) - vh * vh;
    const float c = Unk_Dot3f(dh, dh);
    const float disc2 = b * b + c * (a * -4.0f);
    float t0 = 0.0f, t1 = 0.0f;
    if (b != 0.0f && disc2 > 0.0f) {
        const float q = (b + sqrtf(disc2) * (b < 0.0f ? -1.0f : 1.0f)) * -0.5f;
        t0 = q / a;
        t1 = c / q;
    } else if (disc2 >= 0.0f) {
        const float root = sqrtf(disc2);
        const float a2 = a + a;
        t0 = (root - b) / a2;
        t1 = (-b - root) / a2;
    }
    float t = t0 > 0.0f ? t0 : t1;
    t = t > 0.0f ? t : 0.0f;

    __m128 dir = _mm_sub_ps(_mm_add_ps(_mm_mul_ps(vel, _mm_set1_ps(t)), pTo->m), pFrom->m);
    dir = Unk_NormalizeDir(_mm_blend_ps(dir, _mm_setzero_ps(), 0xa), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
    const __m128 h = _mm_mul_ps(_mm_set1_ps(cosf(angle)), dir);
    const __m128 up = _mm_mul_ps(_mm_set1_ps(sinf(angle)), _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
    return Unk_Vec4(_mm_mul_ps(_mm_add_ps(up, h), _mm_set1_ps(speed)));
}

// @func 0x002c1f90
Process* CarryObject::sub_02c1f90()
{
    if (field_668) {
        Unk_NetPlayerTracker* pTracker = sub_03f1850(g_15d5d40, field_668);
        // Q14: Check the tracker and its record before reading the process ID.
        if (!pTracker || !pTracker->field_08)
            return NULL;
        return Unk_ProcessFromHandle(pTracker->field_08, pTracker->field_10);
    }
    Process* p = Unk_FromPair(field_670);
    if (p)
        return p;
    return GetPlayer(0);
}

// Joint world locator through the joint cache (left alone when there is none).
static inline void Unk_ReadJoint(CarryObject* p, U32 jointNameId, Locator* pOut)
{
    void* pCache = sub_09f88d0(sub_07dcc00(p));
    if (pCache) {
        const I32 index = sub_07e00e0(p, jointNameId);
        if (index >= 0)
            *pOut = *(const Locator*)sub_09f6a80((const Unk_AnimDataSub28*)pCache, index);
    }
}

// @func 0x002c20d0
// Grab joints as locators.  For a ladder / plank: only joints facing pPos (standing, kind 2) or
// facing up (lying, kind 1).
I32 CarryObject::sub_02c20d0(Locator* pOut, U32* pJoints, U32 max, const Unk_Vec4* pPos)
{
    U32 count = 0;
    if (m_numGrabJoints == 0)
        return 0;
    I32 kind = 0;
    if (Unk_IsLadderOrPlank(this)) {
        kind = sub_02cd740();
        if (kind == 0)
            return 0;
    }
    const U32 n = m_numGrabJoints > max ? max : m_numGrabJoints;
    sub_07dcab0(this);   // result unused [V 0x2c214f]
    Locator loc;         // uninitialised until a joint is found [V]
    for (U32 i = 0; i < n; i++) {
        const U32 joint = m_grabJoints[i];
        Unk_ReadJoint(this, joint, &loc);
        bool ok = !Unk_IsLadderOrPlank(this);
        if (!ok) {
            const __m128 axis = Unk_AxisZ(loc.m_rot.m);
            if (kind == 1)
                ok = Unk_Dot3f(axis, _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f)) > 0.5f;
            else if (kind == 2)
                ok = Unk_Dot3f(axis, Unk_NormalizeDir(_mm_sub_ps(loc.m_pos.m, pPos->m), _mm_setzero_ps())) > 0.0f;
        }
        if (ok) {
            pOut[count] = loc;
            pJoints[count] = joint;
            count++;
        }
    }
    return count;
}

// @func 0x002c23a0
Locator CarryObject::sub_02c23a0(U32 jointNameId)
{
    Locator loc;
    Unk_ReadJoint(this, jointNameId, &loc);
    return loc;
}

// @func 0x002c2410
// Name: GetGrabPointsLs [string-evidence: assert function name].
I32 CarryObject::GetGrabPointsLs(Unk_Vec4* aPointLs, U32 maxPoints, const Unk_Vec4* pPos)
{
    RECON_ASSERTF(aPointLs, "aPointLs", CARRY_OBJECT_FILE, "GetGrabPointsLs", 0xf3,
                  "GetGrabPointsLs(): NULL point array");
    RECON_ASSERTF(maxPoints <= kMaxGrabJoints, "maxPoints <= kMaxGrabJoints", CARRY_OBJECT_FILE, "GetGrabPointsLs", 0xf4,
                  "GetGrabPointsLs(): max grab point count is crazy -- this is probably a bug!");
    Locator* aLoc = (Locator*)(((uintptr_t)__builtin_alloca(maxPoints * sizeof(Locator) + 0x10) + 0xf) & ~(uintptr_t)0xf);
    U32* aJoint = (U32*)__builtin_alloca(maxPoints * sizeof(U32) + 0x10);
    const I32 count = sub_02c20d0(aLoc, aJoint, maxPoints, pPos);
    if (count) {
        const Locator own = m_boundFrame.GetLocatorWs();
        for (U32 i = 0; i != (U32)count; i++)
            aPointLs[i] = UnkQ_InvRotate(own.m_rot.m, _mm_sub_ps(aLoc[i].m_pos.m, own.m_pos.m));
    }
    return count;
}

// @func 0x002c2610
// Name: GetBestGrabLocatorWs [string-evidence: assert function name].  The grab locator nearest
// (horizontally) to *pPos within reach; *outLocatorWs holds the first one when none is.
bool CarryObject::GetBestGrabLocatorWs(Locator* outLocatorWs, const Unk_Vec4* pPos)
{
    RECON_ASSERT(outLocatorWs, "outLocatorWs", CARRY_OBJECT_FILE, "GetBestGrabLocatorWs", 0x10e);
    Locator locs[kMaxGrabJoints];
    U32 joints[kMaxGrabJoints];
    const I32 count = sub_02c20d0(locs, joints, kMaxGrabJoints, pPos);
    if (count <= 0)
        return false;
    bool found = false;
    __m128 best = _mm_set1_ps(3.4028234663852886e+38f);
    *outLocatorWs = locs[0];
    for (I32 i = 0; i < count; i++) {
        const __m128 pos = locs[i].m_pos.m;
        if (sub_02ce250(1, Unk_LaneY(pos) - Unk_LaneY(pPos->m))) {
            const __m128 distSq = Unk_DistSqXZ(_mm_sub_ps(pos, pPos->m));
            if (UnkV_AllTrue(_mm_cmplt_ps(distSq, best))) {
                *outLocatorWs = locs[i];
                best = distSq;
                found = true;
            }
        }
    }
    return found;
}

// @func 0x002c2780
Locator CarryObject::sub_02c2780(Process* pHolder)
{
    const U8 index = FindAttachPoint((NdGameObject*)pHolder, Unk_HandPointId(this));
    return GetLocator(sub_07e05f0(pHolder), index);
}

// @func 0x002c27e0
Locator CarryObject::sub_02c27e0(Process* pObj, U32 pointId)
{
    void* pAttach = sub_07e05f0(pObj);
    return GetLocator(pAttach, FindPointIndexById((const Unk_AttachSystem*)pAttach, pointId));
}

// Quarter turns used by sub_02c2830 [V 0x2c2d88..0x2c2e30, 0x2c2f1a..0x2c2fb9]: about y
// (z, y, 0 - x, w) and about z (y, -x, z, w).
static inline __m128 Unk_Turn90Y(__m128 v)
{
    const __m128 n = _mm_sub_ps(_mm_setzero_ps(), v);
    return _mm_blend_ps(_mm_permute_ps(v, 0xc6), _mm_permute_ps(n, 0xc6), 4);
}
static inline __m128 Unk_Turn90Z(__m128 v)
{
    const __m128 n = _mm_xor_ps(v, _mm_castsi128_ps(_mm_set1_epi32((int)0x80000000)));
    return _mm_blend_ps(_mm_permute_ps(v, 0xe1), _mm_permute_ps(n, 0xe1), 2);
}

// @func 0x002c2830
// Rotation of the object in the hand: the hand's axes are snapped to the nearest axes of pObj
// when the DC record asks for it (field_1d: forward, field_1c: up).
void CarryObject::sub_02c2830(NdLocatableObject* pObj, Process* pHolder)
{
    m_f0 = 1;
    const __m128 handRot = sub_02c2780(pHolder).m_rot.m;
    const __m128 objRot = pObj->m_boundFrame.GetLocatorWs().m_rot.m;
    const __m128 handY = Unk_AxisY(handRot);
    const __m128 handZ = Unk_AxisZ(handRot);
    Unk_Vec4 up(handY);
    Unk_Vec4 forward(handZ);
    if (Unk_Def(this)->field_1d && Unk_Def(this)->field_1c) {
        const __m128 objZ = Unk_AxisZ(objRot);
        const __m128 objY = Unk_AxisY(objRot);
        const __m128 handX = Unk_AxisX(handRot);
        const __m128 sign = _mm_castsi128_ps(_mm_set1_epi32((int)0x80000000));
        const __m128 axes[6] = { handX, handY, handZ,
                                 _mm_xor_ps(handX, sign), _mm_xor_ps(handY, sign), _mm_xor_ps(handZ, sign) };
        float bestZ = -1.0f, bestY = -1.0f;
        for (I32 i = 0; i < 6; i++) {
            const float dz = Unk_Dot3f(objZ, axes[i]);
            const float dy = Unk_Dot3f(objY, axes[i]);
            if (dz > bestZ) {
                bestZ = dz;
                forward = axes[i];
            }
            if (dy > bestY) {
                bestY = dy;
                up = axes[i];
            }
        }
    } else if (Unk_Def(this)->field_1d) {
        const __m128 objZ = Unk_AxisZ(objRot);
        float best = -1.0f;
        __m128 v = handZ;
        for (I32 i = 0; i < 4; i++) {
            const float dz = Unk_Dot3f(objZ, v);
            if (dz > best) {
                best = dz;
                forward = v;
            }
            v = Unk_Turn90Y(v);
        }
    } else if (Unk_Def(this)->field_1c) {
        const __m128 objY = Unk_AxisY(objRot);
        float best = -1.0f;
        __m128 v = handY;
        for (I32 i = 0; i < 4; i++) {
            const float dy = Unk_Dot3f(objY, v);
            if (dy > best) {
                best = dy;
                up = v;
            }
            v = Unk_Turn90Z(v);
        }
    }
    field_6f0 = UnkQ_Mul(UnkQ_Conj(handRot), sub_0c6e230(forward, up, true).m);
}

// Locator of the object in pHolder's hand: hand attach point, grab rotation, then the DC
// record's Euler angles and offset (sub_02c30a0, inlined in sub_02c3860).
static inline Locator Unk_HeldLocator(CarryObject* p, Process* pHolder)
{
    const float kDegToRad = 0.01745329238474369f;
    const U8 index = FindAttachPoint((NdGameObject*)pHolder, Unk_HandPointId(p));
    Locator loc = GetLocator(sub_07e05f0(pHolder), index);
    __m128 rot = loc.m_rot.m;
    const float ax = Unk_Def(p)->field_38[0] * kDegToRad;
    const float ay = Unk_Def(p)->field_38[1] * kDegToRad;
    const float az = Unk_Def(p)->field_38[2] * kDegToRad;
    const Unk_Vec4 euler = sub_0cd1360(ax, ay, az, 0);
    rot = UnkQ_Mul(UnkQ_Mul(rot, p->field_6f0.m), euler.m);
    rot = Unk_NormalizeQuat(rot);
    const __m128 offset = Unk_Def(p)->field_40->m;
    loc.m_pos = _mm_add_ps(UnkQ_Rotate(loc.m_rot.m, offset), loc.m_pos.m);
    loc.m_rot = rot;
    return loc;
}

// @func 0x002c30a0
Locator CarryObject::sub_02c30a0(Process* pHolder)
{
    return Unk_HeldLocator(this, pHolder);
}

// Attach point of an NPC carrying the object (sub_02c3340, inlined in sub_02c3de0).
static inline Locator Unk_NpcHeldLocator(CarryObject* p, Process* pNpc)
{
    StringId32 pointId = 0x8a085b70;
    if (Unk_IsLadderOrPlank(p))
        pointId = Unk_HandPointId(p);
    void* pAttach = sub_07e05f0(pNpc);
    return GetLocator(pAttach, FindPointIndexById((const Unk_AttachSystem*)pAttach, pointId));
}

// @func 0x002c3340
Locator CarryObject::sub_02c3340(Process* pNpc)
{
    return Unk_NpcHeldLocator(this, pNpc);
}

// @func 0x002c33d0
// Name: GetThrowVector [string-evidence: assert function name].  b: the velocity of the last
// frame scaled by `scale`; else the DC throw direction in the player's camera space.
Unk_Vec4 CarryObject::GetThrowVector(const Unk_Vec4* pPos, bool b, float scale)
{
    Process* pOwnerGo = sub_02c1f90();
    if (!pOwnerGo)
        return Unk_Vec4(_mm_setr_ps(0.0f, 1.0f, 0.0f, 1.0f));
    const float dt = GetProcessDeltaTime();
    const float rate = dt >= 0.0033333334140479565f ? 1.0f / dt : 0.0f;
    if (b) {
        __m128 v = _mm_mul_ps(_mm_set1_ps(rate), _mm_sub_ps(pPos->m, field_6c0.m_pos.m));
        v = _mm_mul_ps(_mm_set1_ps(scale), v);
        const __m128 lenSq = UnkV_Dot3(v, v);
        if (0.10000000149011612f >= _mm_cvtss_f32(UnkV_SafeSqrt(lenSq)))
            return Unk_Vec4(_mm_setr_ps(0.0f, -0.1f, 0.0f, -0.1f));
        return Unk_Vec4(_mm_mul_ps(_mm_mul_ps(v, UnkV_RsqrtNR(lenSq)), _mm_set1_ps(0.2f)));
    }
    __m128 dir = Unk_Def(this)->field_48->m;
    dir = _mm_blend_ps(_mm_mul_ps(_mm_set1_ps(Unk_Def(this)->field_0c), UnkV_Splat1(dir)), dir, 0xd);
    dir = _mm_mul_ps(_mm_set1_ps(Unk_Def(this)->field_08), dir);
    RECON_ASSERT(pOwnerGo->field_30 == 0xa5a63e9b, "pOwnerGo->IsType(StringId(0xa5a63e9bU))", CARRY_OBJECT_FILE,
                 "GetThrowVector", 0x206);
    return Unk_Vec4(UnkQ_Rotate(sub_074a020(Unk_PlayerScreen(pOwnerGo)).m_rot.m, dir));
}

// @func 0x002c3620
BoundFrame CarryObject::sub_02c3620(const Unk_Vec4* pPos)
{
    BoundFrame frame(m_boundFrame);
    const __m128 from = pPos->m;
    const __m128 d = _mm_blend_ps(_mm_sub_ps(frame.GetLocatorWs().m_pos.m, from), _mm_setzero_ps(), 2);
    const __m128 z = Unk_AxisZ(frame.GetLocatorWs().m_rot.m);
    frame.sub_0a7c0a0(sub_0c6e230(Unk_Vec4(Unk_NormalizeDir(d, z)), Unk_Vec4(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f)), true));
    if (Unk_Def(this)->field_18 > 0.0f) {
        Locator loc = frame.GetLocatorWs();
        loc.m_pos = Unk_SetY(loc.m_pos.m, Unk_LaneY(from) + Unk_Def(this)->field_18);
        frame.SetLocatorWs(loc);
    }
    return frame;
}

// @func 0x002c37f0
// False when p stands on this object (its frame is bound to one of our bodies) or is NULL.
bool CarryObject::sub_02c37f0(Process* p)
{
    if (!p)
        return false;
    BoundFrame frame(((NdLocatableObject*)p)->m_boundFrame);
    const RigidBody* pBody = frame.m_handle.ToBody();
    if (pBody && sub_0a6c2d0(pBody) && sub_0a6c2d0(pBody)->field_a8 == field_a8)
        return false;
    return true;
}

// @func 0x002c3860
void CarryObject::sub_02c3860()
{
    bool noBlend = false;
    if (m_f0 && 1.0f > field_698) {
        const float rate = sub_02d0db0(field_d48);
        noBlend = rate == 0.0f;
        if (!noBlend) {
            float t = GetProcessDeltaTime() * rate + field_698;
            t = t > 0.0f ? t : 0.0f;
            field_698 = t < 1.0f ? t : 1.0f;
        }
    }
    Process* pHolder = sub_02c1f90();
    if (!pHolder)
        return;
    Locator out(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    const Locator held = Unk_HeldLocator(this, pHolder);
    Locator target;
    if (Unk_IsLadderOrPlank(this)) {
        target = sub_02d0bd0(field_d38, &held);
    } else {
        target = held;
        noBlend = false;   // the rate is not looked at here [V 0x2c3ca2]
    }
    if (!noBlend && 1.0f > field_698) {
        const __m128 t = _mm_set1_ps(field_698);
        out.m_pos = _mm_add_ps(field_6a0.m_pos.m, _mm_mul_ps(t, _mm_sub_ps(target.m_pos.m, field_6a0.m_pos.m)));
        out.m_rot = sub_0cd19b0(field_6a0.m_rot, target.m_rot, Unk_Vec4(t));
    } else {
        out = target;
    }
    out.m_rot = Unk_NormalizeQuat(out.m_rot.m);
    sub_07cdd90(out);
}

// @func 0x002c3de0
void CarryObject::sub_02c3de0()
{
    Process* pNpc = Unk_FromPair(field_708);
    if (pNpc)
        sub_07cdd90(Unk_NpcHeldLocator(this, pNpc));
}

// @func 0x002c3f00
void Unk_CarryInteractControl::vf_20(Process* pObj)
{
    vf_00(pObj);
}

// @func 0x002c3f10
U32 CarryObject::vf_460()
{
    return 0x39dfc27c;
}

// @func 0x002c3f20
U32 CarryObject::sub_02c3f20()
{
    return Unk_ScriptPointerGet(&m_pDef) ? Unk_Def(this)->m_typeId : 0xfa6c3b52;
}

// @func 0x002c3f80
// Name: GetBaseCost [string-evidence: assert function name].  A ladder / plank whose grab joints
// are all out of view is made unselectable.
__m128 Unk_CarryInteractControl::vf_58(const void* a, const void* b)
{
    CarryObject* pSelf = Unk_ToCarryObject(a);
    RECON_ASSERT(pSelf, "pSelf", CARRY_OBJECT_FILE, "GetBaseCost", 0x2b5);
    if ((pSelf->m_flags & 0x800) && !sub_0a7f180(pSelf, 0xc82fa912) && !sub_0a7f180(pSelf, 0x0822885e))
        return NdInteractControl::vf_58(a, b);
    const __m128 cost = vf_c8(a, b, false);
    if (Unk_IsLadderOrPlank(pSelf)) {
        Locator locs[kMaxGrabJoints];
        U32 joints[kMaxGrabJoints];
        locs[0] = Locator(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
        NdLocatableObject* pPlayer = (NdLocatableObject*)sub_049c950((Process*)b);
        const Unk_Vec4 pos = pPlayer->m_boundFrame.GetLocatorWs().m_pos;
        const I32 count = pSelf->sub_02c20d0(locs, joints, kMaxGrabJoints, &pos);
        if (count >= 2) {
            const float radius = pSelf->m_f17 ? 1.0f : 0.800000011920929f;
            I32 i = 0;
            for (; i < count; i++) {
                const Unk_Vec4 p = locs[i].m_pos;
                if (sub_0748160(Unk_PlayerScreen(pPlayer), &p, radius))
                    break;
            }
            if (i == count)
                return _mm_setr_ps(3.4028234663852886e+38f, 1.0f, 0.0f, 0.0f);
        }
    }
    return cost;
}

// Virtual call through a raw slot offset, for classes whose layout is declared without them.
#define UNK_VCALL(R, obj, off, ...) \
    ((R (*)(void*, ##__VA_ARGS__))(*(void***)(obj))[(off) / 8])

static inline bool Unk_InNetGame() { return g_15dee08[0x32] != 0; }

static inline Unk_ProcessHandleRec* Unk_RecOf(const Process* p) { return p ? p->m_pHandle : NULL; }
static inline U32 Unk_PidOf(const Process* p) { return p ? p->field_8c : 0; }
static inline Unk_HandlePair Unk_PairOf(const Process* p)
{
    const Unk_HandlePair h = {Unk_RecOf(p), Unk_PidOf(p)};
    return h;
}

// Message without parameters.
static inline void Unk_SendEmpty(Unk_ProcessHandleRec* senderRec, U32 senderPid, StringId32 msg,
                                 Unk_ProcessHandleRec* targetRec, U32 targetPid)
{
    Unk_BoxedValue ret, v0, v1, v2, v3;
    v0.m_type = 0; v1.m_type = 0; v2.m_type = 0; v3.m_type = 0;
    v0.m_value = 0; v1.m_value = 0; v2.m_value = 0; v3.m_value = 0;
    sub_0a71ca0(&ret, senderRec, senderPid, msg, targetRec, targetPid, &v0, &v1, &v2, &v3);
}

// The object can be interacted with: flag bit 11 clear, or lying still / falling.
static inline bool Unk_IsSelectable(const Process* p)
{
    return !(p->m_flags & 0x800) || sub_0a7f180(p, 0xc82fa912) || sub_0a7f180(p, 0x0822885e);
}

// Slot +0x38 of the state object, added by the states of this class: interaction allowed.
static inline bool Unk_StateAllowsInteract(void* pState)
{
    return UNK_VCALL(bool, pState, 0x38)(pState);
}

// Question to the player's carry controller (player +0x11a0, slot +0x1b8; class not declared):
// where would pObj be picked up.  Roles of the outputs [I].
struct Unk_CarryQuery
{
    U32     field_0;     // compared with 2 by GetInteractThresholds
    U32     field_1;
    U32     m_unused[4];
    Locator m_loc0;
    Locator m_loc1;

    bool Ask(Process* pPlayer, CarryObject* pObj)
    {
        const Locator identity(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
        field_0 = 0;
        field_1 = 0;
        for (I32 i = 0; i < 4; i++)
            m_unused[i] = 0;
        m_loc0 = identity;
        m_loc1 = identity;
        void* pCtrl = *(void**)((U8*)pPlayer + 0x11a0);
        return UNK_VCALL(bool, pCtrl, 0x1b8, CarryObject*, Process*, I32, U32*, U32*, U32*, U32*, U32*, U32*,
                         Locator*, Locator*)(pCtrl, pObj, pPlayer, 1, &field_0, &field_1, &m_unused[0],
                                             &m_unused[1], &m_unused[2], &m_unused[3], &m_loc0, &m_loc1);
    }
};

// @func 0x002c4190
bool Unk_CarryInteractControl::sub_02c4190(Process* pObj)
{
    if (!(pObj->m_flags & 0x800))
        return false;
    if (sub_0a7f180(pObj, 0xc82fa912))
        return false;
    return !sub_0a7f180(pObj, 0x0822885e);
}

// @func 0x002c41d0
// Name: GetInteractThresholds [string-evidence: assert function name].
void Unk_CarryInteractControl::vf_50(Unk_InteractRadii* pThresholds, const void* a, const void* b, bool alt)
{
    CarryObject* pSelf = Unk_ToCarryObject(a);
    RECON_ASSERT(pSelf, "pSelf", CARRY_OBJECT_FILE, "GetInteractThresholds", 0x2e0);
    NdInteractControl::vf_50(pThresholds, a, b, alt);
    if (!Unk_IsSelectable(pSelf))
        return;
    RECON_ASSERT(pThresholds, "pThresholds", CARRY_OBJECT_FILE, "GetInteractThresholds", 0x2e7);
    float* pOut = (float*)pThresholds;
    pOut[0] = alt ? -1.0f : -0.699999988079071f;
    if (!Unk_IsLadderOrPlank(pSelf)) {
        pOut[1] = 1.5f;
        return;
    }
    pOut[1] = 4.5f;
    Process* pPlayer = sub_049c950((Process*)b);
    if (pPlayer) {
        Unk_CarryQuery query;
        if (query.Ask(pPlayer, pSelf) && query.field_0 == 2)
            pOut[2] = 2.0f;
    }
}

// @func 0x002c4420
// Name: GetHudIcon [string-evidence: assert function name].
U32 Unk_CarryInteractControl::vf_98(const void* a, Process* pWho)
{
    CarryObject* pSelf = Unk_ToCarryObject(a);
    RECON_ASSERT(pSelf, "pSelf", CARRY_OBJECT_FILE, "GetHudIcon", 0x315);
    void* pState = sub_0a7dd80(pSelf);
    if (Unk_IsSelectable(pSelf) && (!pState || Unk_StateAllowsInteract(pState))) {
        const Unk_CarryObjectDef* pDef = (const Unk_CarryObjectDef*)Unk_ScriptPointerGet(&pSelf->m_pDef);
        if (pDef)
            return vf_08(a, Unk_RecOf(pWho), Unk_PidOf(pWho)) == 1 ? pDef->field_54 : pDef->field_58;
    }
    return NdInteractControl::vf_98(a, pWho);
}

// @func 0x002c4590
// Name: GetInteractionRadius [string-evidence: assert function name].  Larger for a ladder /
// plank in the pose sub_02cd740() == 1.
Unk_Vec4 Unk_CarryInteractControl::vf_48(const void* a, const void* b, const float* p)
{
    CarryObject* pSelf = Unk_ToCarryObject(a);
    RECON_ASSERT(pSelf, "pSelf", CARRY_OBJECT_FILE, "GetInteractionRadius", 0x32a);
    if (Unk_IsSelectable(pSelf) && Unk_IsLadderOrPlank(pSelf) && pSelf->sub_02cd740() == 1) {
        bool valid = false;
        pSelf->sub_02d12f0(Unk_RecOf((const Process*)b), Unk_PidOf((const Process*)b), &valid);
        if (valid) {
            const float* pDef = (const float*)sub_07ac430();
            if (pDef)
                return Unk_Vec4(_mm_set1_ps(pDef[2] + 1.7999999523162842f));
        }
    }
    return NdInteractControl::vf_48(a, b, p);
}

// pUser is not standing on the object and the object is not locked (flag 0x20).
static inline bool Unk_CanPickUp(CarryObject* pSelf, Process* pUser)
{
    return pUser && !(pSelf->Unk_Flags() & 0x20) && pSelf->sub_02c37f0(pUser);
}

// @func 0x002c46f0
// Name: DrawInteractHudIcon [string-evidence: assert function name].
void Unk_CarryInteractControl::vf_60(const void* a, const void* b, bool c, bool d)
{
    CarryObject* pSelf = Unk_ToCarryObject(a);
    Process* pUser = (Process*)b;
    RECON_ASSERT(pSelf, "pSelf", CARRY_OBJECT_FILE, "DrawInteractHudIcon", 0x348);
    if (!Unk_IsSelectable(pSelf)) {
        NdInteractControl::vf_60(a, b, c, d);
        return;
    }
    RECON_ASSERT(pUser, "pUser", CARRY_OBJECT_FILE, "DrawInteractHudIcon", 0x34c);
    if (Unk_CanPickUp(pSelf, pUser))
        vf_b8(a, pUser, d, vf_08(a, pUser->m_pHandle, pUser->field_8c), false);
}

// @func 0x002c48b0
// Name: RequestInteract [string-evidence: assert function name].
void Unk_CarryInteractControl::vf_28(Process* pObj, Process* pWho, bool a, bool b)
{
    CarryObject* pSelf = Unk_ToCarryObject(pObj);
    RECON_ASSERT(pSelf, "pSelf", CARRY_OBJECT_FILE, "RequestInteract", 0x35c);
    void* pState = sub_0a7dd80(pSelf);
    if (!Unk_IsSelectable(pSelf) || (pState && !Unk_StateAllowsInteract(pState))) {
        NdInteractControl::vf_28(pObj, pWho, a, b);
        return;
    }
    if (a || !Unk_CanPickUp(pSelf, pWho))
        return;
    if (Unk_InNetGame())
        sub_041d1a0(pWho, pSelf->field_a8);
    else
        Unk_SendEmpty(Unk_RecOf(pObj), Unk_PidOf(pObj), 0x4825a9f1, pWho->m_pHandle, pWho->field_8c);
}

// @func 0x002c4b30
// Name: GetGrabPoints [string-evidence: assert function name].  Slot +0x40 (see the header).
U32 Unk_CarryInteractControl::GetGrabPoints(const void* a, Unk_Vec4* pOut, U32 max, const Unk_Vec4* pPos)
{
    CarryObject* pSelf = Unk_ToCarryObject(a);
    RECON_ASSERT(pSelf, "pSelf", CARRY_OBJECT_FILE, "GetGrabPoints", 0x37a);
    const Unk_Vec4 pos = *pPos;
    return pSelf->GetGrabPointsLs(pOut, max, &pos);
}

// @func 0x002c4bd0
// Name: OnInteract [string-evidence: assert function name].
void Unk_CarryInteractControl::vf_10(Process* pObj, Process* pWho, const Unk_InteractAnimArgs*)
{
    CarryObject* pSelf = Unk_ToCarryObject(pObj);
    RECON_ASSERT(pSelf, "pSelf", CARRY_OBJECT_FILE, "OnInteract", 0x384);
    if (Unk_InNetGame()) {
        Unk_NetPlayerTracker* pTracker = sub_03f42e0(g_15d5d40, pWho);
        if (pTracker)
            pSelf->field_668 = pTracker->vf_00();
        sub_041da90(pWho, pSelf->field_a8, -1.0f);
    } else {
        pSelf->field_670 = Unk_PairOf(pWho);
    }
    pSelf->field_610 = Unk_PairOf(pWho);
    if (Unk_IsLadderOrPlank(pSelf)) {
        sub_0909670((RigidBody*)pSelf->m_body, 0xc);
        Unk_ActionPack* pA = NULL;
        Unk_ActionPack* pB = NULL;
        if (pSelf->sub_02cd3b0(&pA, &pB) && sub_0877980(pA)) {
            UNK_VCALL(void, pA, 0x50)(pA);
            UNK_VCALL(void, pB, 0x50)(pB);
        }
    }
    pSelf->field_634 = -1;
}

// @func 0x002c4d60
void Unk_CarryInteractControl::vf_30(Process* pObj, Process* pWho, U32 c)
{
    if (Unk_IsSelectable(pObj))
        Unk_SendEmpty(pObj->m_pHandle, pObj->field_8c, 0x4825a9f1, Unk_RecOf(pWho), Unk_PidOf(pWho));
    else
        NdInteractControl::vf_30(pObj, pWho, c);
}

// @func 0x002c4e70
void Unk_CarryInteractControl::vf_38(Process* pObj, U32 a, float b)
{
    if (sub_0a7f180(pObj, 0xc82fa912)) {
        sub_0c84ff0(0x16, 1);
        sub_0c84ff0(0x16, 0);
        g_15deb40.RemoveNetInteractable(pObj->field_a8, true);
    } else {
        NdInteractControl::vf_38(pObj, a, b);
    }
}

// @func 0x002c4f00
// Name: Init [string-evidence: assert function name].
I32 CarryObject::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    const __m128 identity = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    RigidBody* pBody = (RigidBody*)m_body;
    sub_0c84ff0(0x16, 1);
    sub_0c84ff0(0x16, 0);
    field_608 = 0;
    Unk_Flags() = 0;
    const EntitySpawner* pSpawner = *(EntitySpawner**)((U8*)pInfo + 0x58);   // Unk_SpawnInfo_14ed1f0's spawner
    field_608 = pSpawner ? pSpawner->m_nameId : 0;

    U32 defId;
    if (pInfo->field_28) {
        defId = *(const U32*)pInfo->field_28;
    } else {
        const U32 def = 0x0a2a0d81;
        defId = Unk_InfoGetU32(pInfo, 0xd56e2826, &def);
    }
    Unk_ScriptPointer ptr;
    ptr.m_ptr = NULL;
    ptr.m_loadCount = -1;
    ptr.m_id = defId;
    ptr.m_pInfo = NULL;
    sub_002e8f0(&ptr);
    m_pDef.m_ptr = ptr.m_ptr;
    m_pDef.m_id = ptr.m_id;
    m_pDef.m_pInfo = ptr.m_pInfo;
    m_pDef.m_loadCount = ptr.m_loadCount;
    if (!Unk_ScriptPointerGet(&m_pDef))
        return 0xcf10002;

    Unk_Flags() = Unk_Def(this)->m_flags;
    field_600 = Unk_Def(this)->field_10;
    field_530 = _mm_setzero_ps();
    Unk_DropRequest() = 0;
    field_634 = -1;
    field_d50 = Locator(_mm_setzero_ps(), identity);
    field_550 = 0.0f;
    field_560 = _mm_setzero_ps();
    m_f4 = 0; m_f5 = 0; m_f6 = 0;
    m_f9 = 0; m_f10 = 0; m_f11 = 0; m_f12 = 0;
    m_f15 = 0; m_f16 = 0;
    m_f19 = 0; m_f20 = 0; m_f21 = 0; m_f22 = 0;
    field_640 = 0;
    field_648 = 0;

    const I32 def638 = 0;
    field_638 = Unk_InfoGetI32(pInfo, 0x04792901, &def638);
    const I32 def63c = 1;
    field_63c = Unk_InfoGetI32(pInfo, 0x4a63b752, &def63c);
    const float def650 = 0.0f;
    field_650 = Unk_InfoGetF32(pInfo, 0xb1578c13, &def650);
    const float def654 = 0.0f;
    field_654 = Unk_InfoGetF32(pInfo, 0xfcc661d5, &def654);
    const U32 def658 = 0xac2b085e;
    field_658 = Unk_InfoGetU32(pInfo, 0x6087e2e9, &def658);
    const float def65c = -1.0f;
    field_65c = Unk_InfoGetF32(pInfo, 0x25f154ce, &def65c);
    const bool def13 = false;
    m_f13 = Unk_InfoGetBool(pInfo, 0x2dcd9dbc, &def13);
    const bool def14 = false;
    m_f14 = Unk_InfoGetBool(pInfo, 0x5b960919, &def14);
    const bool def17 = false;
    m_f17 = Unk_InfoGetBool(pInfo, 0x7f126deb, &def17);
    m_f0 = 0;
    field_668 = 0;
    field_670.m_rec = NULL;
    field_670.m_pid = 0;
    field_698 = 0.0f;
    field_6c0 = Locator(_mm_setzero_ps(), identity);
    field_6f0 = identity;
    sub_0a75080(&field_6e0, 0.0f);
    field_700 = 0;
    field_d48 = 0;
    field_d50 = Locator(_mm_setzero_ps(), identity);
    field_550 = 0.0f;
    m_f10 = 0;
    m_f11 = 0;
    field_d70 = 0;
    field_d80 = _mm_setzero_ps();
    field_d90 = Locator(_mm_setzero_ps(), identity);
    field_db0 = 0;
    field_db8 = 1.0f;
    field_db4 = 1.0f;
    field_dbc = 5;
    ChangeParentProcess(g_1769bb0.field_f8);

    const I32 err = NdRigidBodyObject::vf_60(pInfo);
    if (err != 0)
        return err;
    field_50c = 0;
    Unk_Ctrl(this)->vf_b0(this, pInfo, Unk_Def(this)->m_interactDefId, false, false);
    field_6c0 = m_boundFrame.GetLocatorWs();
    sub_0a7f3f0(this, sub_079f700(g_1524a70.field_48, field_3d0));

    sub_0904800(pBody, false);
    const bool defFixed = false;
    sub_0908d70(pBody, Unk_InfoGetBool(pInfo, 0xdbd3f292, &defFixed) ? 2 : 3);
    *(void**)(m_body + 0x80) = Unk_Listener();   // the body's contact listener
    sub_09094f0(pBody, true);
    if (Unk_Flags() & 1)
        SetRestitution(pBody, g_151a4c0);
    sub_0909670(pBody, (Unk_Flags() & 0x10) ? 9 : 0xc);
    InitPhysFx(this, m_body);
    m_body[0xaf] |= 1;
    if (sub_07e64f0(this)) {
        SetNavBlocker(this, sub_08879e0(&g_167b450, this, 2, 0));
        sub_02c5a90();
        *(float*)((U8*)field_260 + 0x28) = 0.5f;
    }

    field_570 = NULL;
    if (Unk_InNetGame()) {
        sub_0908d70(pBody, 2);
        Unk_07fde00* pRegion = (Unk_07fde00*)operator new(0x40);
        sub_07fde00(pRegion, vf_460(), true);
        sub_07dea80(this, pRegion);
        field_530 = m_boundFrame.GetLocatorWs().m_pos;
        if (!(Unk_Flags() & 0x20) && pInfo->field_3c != 1) {
            const int32_t frame = 0;
            g_15deb40.AddNetInteractable(this, &frame);
        }
        field_570 = new Unk_NetSimpleSnapshot();
        EntitySpawner* pOwner = (EntitySpawner*)vf_138();
        if (pOwner)
            pOwner->m_flags |= 4;
    }

    m_f1 = 0;
    m_numGrabJoints = 0;
    m_grabJoints = NULL;
    field_d38 = 0;
    field_d40 = 0;
    field_d44 = 0;
    if (Unk_ScriptPointerGet(&m_pDef)) {
        const U32 count = Unk_Def(this)->m_numGrabJoints;
        if (count != 0) {
            RECON_ASSERTF(count <= kMaxGrabJoints, "count <= kMaxGrabJoints", CARRY_OBJECT_FILE, "Init", 0x473,
                          "grab joint count is crazy -- this is probably a bug!");
            m_grabJoints = new U32[count];
            U32 valid = 0;
            for (U32 i = 0; i != count; i++) {
                const U32 joint = Unk_Def(this)->m_grabJoints[i];
                if (sub_07e00e0(this, joint) >= 0) {
                    m_grabJoints[valid++] = joint;
                } else {
                    sub_0c84610(3);
                    sub_0c84640("CarryObject %s: Invalid joint %s\n", vf_30(), "");
                }
            }
            m_numGrabJoints = valid;
        }
        field_d40 = Unk_Def(this)->field_30;
        field_d44 = Unk_Def(this)->field_34;
    }
    if (Unk_IsLadder(this))
        sub_02cd4e0();
    if (Unk_IsPlank(this) && !m_f17)
        sub_02cd560();
    m_f18 = 0;

    if (!Unk_InNetGame()) {
        bool probing = false;
        if (Unk_IsLadderOrPlank(this) && sub_02cd740() == 2) {
            vf_678();
            probing = true;
        }
        if (!Unk_InNetGame()) {
            const bool plank = Unk_IsPlank(this);
            if (!probing && plank && sub_02cd740() == 1)
                vf_680();
        }
    }

    U32 nameId = Unk_ScriptPointerGet(&m_pDef) ? Unk_Def(this)->field_8c : 0;
    nameId = Unk_InfoGetU32(pInfo, 0xcb7c8b47, &nameId);
    Unk_ActionPack* pA = NULL;
    Unk_ActionPack* pB = NULL;
    if (nameId != 0 && sub_02cd3b0(&pA, &pB)) {
        // Both packs are traversal action packs (unk/nav.h: flag bits 6 / 7 at +0x1a4, +0x258).
        const U64 value = (U32)sub_08eb3d0(nameId);
        if (*(U16*)((U8*)pB + 0x1a4) & 0xc0)
            *(U64*)((U8*)pB + 0x258) = value;
        if (*(U16*)((U8*)pA + 0x1a4) & 0xc0)
            *(U64*)((U8*)pA + 0x258) = value;
    }
    sub_0c84ff0(0x16, 1);
    sub_0c84ff0(0x16, 0);
    return 0;
}

// Float to half: exponent rebiased, mantissa truncated, 0 below the half range, infinity above it.
static inline U16 Unk_FloatToHalf(U32 bits)
{
    const U32 exp = (bits >> 23) & 0xff;
    const U32 shifted = bits << 3;
    U32 half = ((shifted & 0xfc000000) + (shifted & 0x03ff0000) + 0x40000000) >> 16;
    half = exp > 0x70 ? half : 0;
    half = exp > 0x8e ? 0x7c00 : half;
    return (U16)(half | ((bits >> 16) & 0x8000));
}

// @func 0x002c5a90
// Nav blocker (+0x260): mesh under the object, own position in halves, height of the bounds [I].
void CarryObject::sub_02c5a90()
{
    U8* pBlocker = (U8*)field_260;
    if (!pBlocker)
        return;
    Unk_NavMeshMgr* pMgr = g_1520860;
    const Unk_Vec4 pos = m_boundFrame.GetLocatorWs().m_pos;
    const Unk_NavMesh* pMesh = sub_089a690(pMgr, pos, g_1133080);
    Unk_NavMeshHandle hMesh;
    sub_08990b0(&hMesh, pMesh);
    *(Unk_NavMeshHandle*)(pBlocker + 0x10) = hMesh;
    const __m128i local = _mm_castps_si128(m_boundFrame.m_loc.m_pos.m);
    *(U16*)(pBlocker + 0) = Unk_FloatToHalf((U32)_mm_cvtsi128_si32(local));
    *(U16*)(pBlocker + 2) = Unk_FloatToHalf((U32)_mm_extract_epi32(local, 1));
    *(U16*)(pBlocker + 4) = Unk_FloatToHalf((U32)_mm_extract_epi32(local, 2));
    void* pDraw = sub_07e0050(this);
    if (pDraw)
        *(float*)(pBlocker + 0x28) = *(const float*)((const U8*)sub_0acf4e0(pDraw) + 0xc);
}

// @func 0x002c5c20
void CarryObject::vf_158()
{
    sub_0c84ff0(0x16, 1);
    sub_0c84ff0(0x16, 0);
    NdRigidBodyObject::vf_158();
    if (Unk_IsLadder(this))
        sub_02cd4e0();
    if (Unk_IsPlank(this) && !m_f17)
        sub_02cd560();
}

template <class T>
static inline void Unk_RelocatePtr(T*& p, I64 delta, uintptr_t lo, uintptr_t hi)
{
    const uintptr_t v = (uintptr_t)p;
    if (v < hi && v >= lo && v != 0)
        p = (T*)(v + delta);
}

// @func 0x002c5ca0
void CarryObject::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    Unk_Ctrl(this)->vf_18(delta, lo, hi);
    Unk_RelocatePtr(field_570, delta, lo, hi);
    Unk_RelocatePtr(m_hitList.m_data, delta, lo, hi);
    Unk_RelocatePtr(m_grabJoints, delta, lo, hi);
    NdRigidBodyObject::vf_10(delta, lo, hi);
}

// Damage point of the attack info (record +0xc0, stride 0x50, 24 of them [V 0x3c350]).
struct Unk_DamagePoint
{
    Unk_Vec4        m_pos;         // +0x00 [V]
    Unk_Vec4        m_impactDir;   // +0x10 [N assert]
    Unk_Vec4        m_normal;      // +0x20 [V] -m_impactDir; name [I]
    RigidBodyHandle m_body;        // +0x30 [V]
    void*           field_40;      // +0x40 [V] body +0x40
    U32             field_48;      // +0x48 [V] 0
    U32             pad_4c;
};
static_assert(sizeof(Unk_DamagePoint) == 0x50, "Unk_DamagePoint size");

// Attack info built on the stack (0x9c0 bytes): the record Unk_NetAttack (unk/game-net.h) plus
// the members of the derived class with the vtable g_1476240.  File-local overlay.
struct Unk_CarryAttackInfo
{
    alignas(16) U8 m_data[0x9c0];

    Unk_NetAttack*   Net()    { return (Unk_NetAttack*)m_data; }
    Unk_DamagePoint* Points() { return (Unk_DamagePoint*)(m_data + 0xc0); }
    BoundFrame*      Frame()  { return (BoundFrame*)(m_data + 0x880); }
    U16&             Bits()   { return *(U16*)(m_data + 0x9b4); }

    Unk_CarryAttackInfo()
    {
        sub_003c350(Net(), 0);
        *(void* const**)m_data = g_1476240 + 2;
        sub_0a7b8e0(Frame());
        for (U32 i = 0x8f0; i < 0x9b0; i += 0x10)
            *(Unk_Vec4*)(m_data + i) = _mm_setzero_ps();
        *(U32*)(m_data + 0x9b0) = 0;
        Bits() &= 0xfc00;
        *(U32*)(m_data + 0x8e0) = 4;
    }
    ~Unk_CarryAttackInfo() { sub_003c7e0(Net()); }
};

// @func 0x002c5d50
// Name: OnAddContact [string-evidence: assert function name].  pSelf's body touched pBody (of
// pOther, or NULL): break / explode soon after a throw, make a noise, damage a character once.
void OnAddContact(CarryObject* pSelf, RigidBody* pBody, Process* pOther)
{
    sub_0909570((RigidBody*)pSelf->m_body, 1.0f, 1.0f);
    if ((pSelf->Unk_Flags() & 4) && sub_0a7f240(pSelf) == 0x0822885e &&
        0.699999988079071f > sub_0a75130(&pSelf->field_6e0))
        pSelf->m_f1 = 1;
    if (sub_0a7f240(pSelf) == 0x0822885e) {
        const Unk_Vec4 pos = pSelf->m_boundFrame.GetLocatorWs().m_pos;
        sub_01d0bb0(0xc6fe7863, &pos, pSelf, (U8)sub_0909740(pBody), 1.0f);
    }
    const U32 stateId = sub_0a7f240(pSelf);
    if (!pOther || stateId != 0x0822885e || !Unk_TypeRecordIsA(pOther->field_38, &g_1645530))
        return;
    for (U32 i = 0; i < pSelf->m_hitList.m_size; i++) {
        if (Unk_FromPair(pSelf->m_hitList.m_data[i]) == pOther)
            return;
    }
    if (Unk_FromPair(pSelf->field_610) == pOther)
        return;

    Unk_ProcessHandleRec* const otherRec = pOther->m_pHandle;
    const U32 otherPid = pOther->field_8c;
    RECON_ASSERTF(pSelf->m_hitList.m_size < pSelf->m_hitList.m_allocSize, "m_size < m_allocSize",
                  "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/../../shared/src\\corelib/containers/list-array.h",
                  "PushBack", 0xc4, "ListArray: m_size(%u) met or exceeded m_allocSize(%u)",
                  pSelf->m_hitList.m_size, pSelf->m_hitList.m_allocSize);
    pSelf->m_hitList.m_data[pSelf->m_hitList.m_size].m_rec = otherRec;
    pSelf->m_hitList.m_data[pSelf->m_hitList.m_size].m_pid = otherPid;
    pSelf->m_hitList.m_size++;

    Unk_CarryAttackInfo attackInfo;
    attackInfo.Net()->m_attackerRec = pSelf->m_pHandle;
    attackInfo.Net()->m_attackerId = pSelf->field_8c;
    attackInfo.Net()->m_sourceWeaponId = 0;
    *attackInfo.Frame() = pSelf->m_boundFrame;
    attackInfo.Bits() &= ~9;
    attackInfo.Net()->m_damage = 0;
    attackInfo.Net()->field_840 = 0.0f;
    *(U32*)(attackInfo.m_data + 0xb4) = 1;   // one damage point [I]
    Unk_DamagePoint& point = attackInfo.Points()[0];
    RigidBodyHandle hBody;
    sub_0a6dec0(&hBody, pBody);
    point.m_body = hBody;
    point.m_pos = pSelf->m_boundFrame.GetLocatorWs().m_pos;
    point.m_impactDir = Unk_NormalizeDir(pSelf->field_230.m, _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
    point.field_48 = 0;
    point.m_normal = _mm_sub_ps(_mm_setzero_ps(), point.m_impactDir.m);
    point.field_40 = *(void**)((U8*)pBody + 0x40);
    RECON_ASSERT(Unk_Dot3f(point.m_impactDir.m, point.m_impactDir.m) > 0.0f,
                 "LengthSqr(attackInfo.m_damageInfo.m_damagePoints[0].m_impactDir) > 0.0f", CARRY_OBJECT_FILE,
                 "OnAddContact", 0x503);
    sub_003c800(attackInfo.Net(), pOther->m_pHandle, pOther->field_8c);
}

// @func 0x002c62b0
// p was already hit by the current throw.
bool CarryObject::sub_02c62b0(Process* p)
{
    if (!p)
        return false;
    for (const Unk_HandlePair* pHit = m_hitList.m_data; pHit != m_hitList.m_data + m_hitList.m_size; pHit++) {
        if (Unk_FromPair(*pHit) == p)
            return true;
    }
    return false;
}

static inline Process* Unk_BodyOwner(const void* pBody)
{
    return Unk_ProcessFromHandle(*(Unk_ProcessHandleRec* const*)((const U8*)pBody + 0x88),
                                 *(const U32*)((const U8*)pBody + 0x90));
}

// Contact listener embedded at CarryObject +0x510 (vtable 0x14a1958; it occupies only its vptr:
// +0x518 and +0x51c belong to CarryObject).  Slots +0x10 and +0x20..+0x38 are the base class's
// (0x90f0a0, 0x4bd50, 0x4bd60, 0x4bd70, 0x4bd80; the bodies belong to other TUs).
class Unk_CarryObjectListener
{
public:
    virtual ~Unk_CarryObjectListener();                               // D1 0x2ca370, D0 0x2ca380
    virtual void vf_10();                                             // +0x10 0x90f0a0
    virtual void vf_18(RigidBody* pBody, U64 a2, Unk_HkRigidBody* pOther);   // +0x18 0x2c63c0
    virtual void vf_20();                                             // +0x20 0x04bd50
    virtual void vf_28();                                             // +0x28 0x04bd60
    virtual void vf_30();                                             // +0x30 0x04bd70
    virtual void vf_38();                                             // +0x38 0x04bd80
};

// @func 0x002c63c0
void Unk_CarryObjectListener::vf_18(RigidBody* pBody, U64, Unk_HkRigidBody* pOther)
{
    if (!Unk_BodyOwner(pBody))
        return;
    CarryObject* pOwner = (CarryObject*)Unk_BodyOwner(pBody);
    RigidBody* pOtherBody = NULL;
    Process* pOtherProcess = NULL;
    if ((*(const U64*)((const U8*)pOther + 0x18) & 3) == 1) {
        pOtherBody = sub_0904fa0(pOther);
        pOtherProcess = pOtherBody ? Unk_BodyOwner(pOtherBody) : NULL;
    }
    OnAddContact(pOwner, pOtherBody, pOtherProcess);
}

// @func 0x002c6590
void CarryObject::sub_02c6590(const Unk_Vec4* pPos, bool b)
{
    field_540 = *pPos;
    Unk_DropRequest() = 1;
    if (b)
        sub_0a75080(&field_524, 0.5f);
}

// @func 0x002c65c0
void CarryObject::sub_02c65c0(const Unk_Vec4* pPos, bool b)
{
    field_540 = *pPos;
    Unk_DropRequest() = 2;
    if (b)
        sub_0a75080(&field_524, 0.5f);
}

static inline float Unk_FrameRate()   // 1 / dt, 0 for a frame shorter than 1/300 s
{
    const float dt = GetProcessDeltaTime();
    return dt >= 0.0033333333414047956f ? 1.0f / dt : 0.0f;
}

// Flag bit 1 of the first animate controller (+0x34) [I: driven by animation].
static inline bool Unk_AnimDriven(const Unk_SsAnimateSimple* p) { return (((const U8*)p)[0x34] & 2) != 0; }

// Hit record of the simple probe (0x60 bytes): the members its users initialise.
struct Unk_CarryProbeOut
{
    Unk_Vec4 field_00;
    U8       pad_10[0x10];
    void*    field_20;
    float    field_28;
    U32      pad_2c;
    U32      field_30[7];
    U32      pad_4c;
    U32      field_50;
    U32      pad_54[3];
    Unk_CarryProbeOut() : field_00(_mm_setzero_ps()), field_20(NULL), field_28(-1.0f), field_50(0)
    {
        for (I32 i = 0; i < 7; i++)
            field_30[i] = 0;
    }
};

static inline void Unk_FillFilter(Unk_ProbeFilter28* p, U64 layers, const Process* pIgnore)
{
    p->m_layers = layers;
    p->field_08 = 0;
    p->field_10 = Unk_RecOf(pIgnore);
    p->field_18 = Unk_PidOf(pIgnore);
    p->field_20 = 0;
}

// @func 0x002c65f0
// Let go: linear and angular velocity from the request (1 drop, 2 released by the throw arc, 3
// ladder / plank placement in TU 358; request 4 is left pending), then PhysicsMove.
void CarryObject::sub_02c65f0()
{
    RigidBody* pBody = (RigidBody*)m_body;
    const I32 request = Unk_DropRequest();
    if (request == 4)
        return;
    Unk_DropRequest() = 0;
    if (request == 3) {
        sub_02d14b0();
        return;
    }
    if (Unk_IsLadder(this))
        field_2f0 |= 2;

    // Angular velocity: rotation of the last frame, at most 30 degrees of it, a quarter.
    const __m128 rate = _mm_set1_ps(Unk_FrameRate());
    const __m128 rot = m_boundFrame.GetLocatorWs().m_rot.m;
    const __m128 pos = m_boundFrame.GetLocatorWs().m_pos.m;
    const __m128 delta = UnkQ_Mul(rot, UnkQ_Conj(field_6c0.m_rot.m));
    const __m128 axis = Unk_NormalizeDir(_mm_permute_ps(delta, 0x64), _mm_setzero_ps());
    const __m128 w = _mm_min_ps(_mm_set1_ps(1.0f), _mm_max_ps(_mm_set1_ps(-1.0f), UnkV_Splat3(delta)));
    float angle = acosf(_mm_cvtss_f32(w));
    const float absAngle = _mm_cvtss_f32(UnkV_Abs(_mm_set_ss(angle)));
    if (absAngle > 0.5235987901687622f)
        angle *= 0.5235987901687622f / absAngle;
    Unk_Vec4 angVel(_mm_mul_ps(_mm_mul_ps(_mm_mul_ps(_mm_set1_ps(angle), rate), _mm_set1_ps(0.25f)), axis));
    if (field_700 == 1)
        angVel = UnkQ_Rotate(m_boundFrame.GetLocatorWs().m_rot.m, _mm_set_ss(6.806784629821777f));

    // Do not let the hand push the object through a wall.
    Unk_CarryProbeOut out;
    sub_0923d00("", 0, "");
    const Unk_Vec4 dir(_mm_sub_ps(pos, field_540.m));
    const float radius = Unk_Def(this)->field_50;
    Process* pIgnore;
    if (UNK_VCALL(const U8*, this, 0x4b8)(this)) {
        // Object returned by slot +0x4b8: process handle {record, id} at +8 [V].
        const U8* pAttached = UNK_VCALL(const U8*, this, 0x4b8)(this);
        pIgnore = Unk_FromPair(*(const Unk_HandlePair*)(pAttached + 8));
    } else {
        pIgnore = sub_02c1f90();
    }
    Unk_ProbeFilter28 filter;
    Unk_FillFilter(&filter, 0x10001a, pIgnore);
    const float hit = _SimpleProbe(&field_540, &dir, &out, &filter, radius, false, 0, 0.0f);
    if (hit >= 0.0f) {
        Locator loc = m_boundFrame.GetLocatorWs();
        const __m128 end = m_boundFrame.GetLocatorWs().m_pos.m;
        loc.m_pos = _mm_add_ps(field_540.m, _mm_mul_ps(_mm_set1_ps(hit), _mm_sub_ps(end, field_540.m)));
        sub_07cdd90(loc);
        sub_090b4b0(pBody, &loc);
        m_f2 = 1;
    }

    Unk_Vec4 vel;
    if (request != 1 && m_f3) {
        const __m128 throwDir = Unk_Def(this)->field_48->m;
        const __m128 scaledY = _mm_mul_ps(_mm_set1_ps(Unk_Def(this)->field_0c), UnkV_Splat1(throwDir));
        const __m128 v = _mm_mul_ps(_mm_set1_ps(Unk_Def(this)->field_08), _mm_blend_ps(scaledY, throwDir, 0xd));
        float speed = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(v, v))) * 1.5f;
        if (Unk_Flags() & 2)
            speed *= 0.5833333134651184f;
        const Unk_Vec4 targetVel(UnkQ_Rotate(field_580.GetLocatorWs().m_rot.m, field_5e0.m));
        const Unk_Vec4 from = m_boundFrame.GetLocatorWs().m_pos;
        const Unk_Vec4 to = field_580.GetLocatorWs().m_pos;
        vel = sub_02c1b50(&from, &to, &targetVel, field_700, speed);
    } else if (request == 2) {
        sub_0a7dce0(this);
        vel = g_160f960.m_20;
    } else {
        const __m128 now = m_boundFrame.GetLocatorWs().m_pos.m;
        if (sub_02c1f90()) {
            const float frameRate = Unk_FrameRate();
            const __m128 v = _mm_mul_ps(_mm_sub_ps(now, field_6c0.m_pos.m), _mm_set1_ps(frameRate));
            const __m128 lenSq = UnkV_Dot3(v, v);
            if (0.10000000149011612f >= _mm_cvtss_f32(UnkV_SafeSqrt(lenSq)))
                vel = _mm_setr_ps(0.0f, -0.10000000149011612f, 0.0f, -0.10000000149011612f);
            else
                vel = _mm_mul_ps(_mm_mul_ps(v, UnkV_RsqrtNR(lenSq)), _mm_set1_ps(0.20000000298023224f));
        } else {
            vel = _mm_setr_ps(0.0f, 1.0f, 0.0f, 1.0f);
        }
    }
    sub_0909570(pBody, 0.0f, 1.0f);
    sub_0909b90(pBody, &vel, &angVel);
    if (sub_0a750e0(&field_524) && (Unk_Flags() & 0x10))
        sub_0909670(pBody, 9);
    else if (!Unk_IsLadderOrPlank(this))
        sub_0909670(pBody, 0xc);
    U32 motion = 3;
    if (m_pSsAnimateCtrl) {
        const bool driven = Unk_AnimDriven(*m_pSsAnimateCtrl);
        sub_0904800(pBody, false);
        if (driven)
            motion = 2;
    } else {
        sub_0904800(pBody, false);
    }
    sub_0908d70(pBody, motion);
    sub_0a75080(&field_6e0, 1.0f);
    if (request == 2)
        field_6e4 = 0.5f;

    if (field_700 == 1) {   // advance one frame by hand
        Locator loc = m_boundFrame.GetLocatorWs();
        loc.m_pos = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(GetProcessDeltaTime()), vel.m), loc.m_pos.m);
        const float ax = GetProcessDeltaTime() * _mm_cvtss_f32(angVel.m);
        const float ay = GetProcessDeltaTime() * _mm_cvtss_f32(UnkV_Splat1(angVel.m));
        const float az = GetProcessDeltaTime() * _mm_cvtss_f32(UnkV_Splat2(angVel.m));
        loc.m_rot = UnkQ_Mul(loc.m_rot.m, sub_0cd1360(ax, ay, az, 0).m);
        sub_090b4b0(pBody, &loc);
        sub_07cdd90(loc);
    }
    vf_660();
    m_hitList.m_size = 0;
    Process* pHolder = sub_02c1f90();
    BoundFrame* pFrame = &m_boundFrame;
    if (pHolder) {
        field_610.m_rec = pHolder->m_pHandle;
        field_610.m_pid = pHolder->field_8c;
        NdLocatableObject* pThrower = (NdLocatableObject*)Unk_FromPair(field_610);
        if (pThrower)
            pFrame = &pThrower->m_boundFrame;
    } else {
        field_610.m_rec = NULL;
        field_610.m_pid = 0;
    }
    field_620 = pFrame->GetLocatorWs().m_pos;
}

// Explosion from the parameters at pFrame; network games announce it to the explosion process.
static inline void Unk_Explode(const Unk_ExplosionParams* pParams, const BoundFrame* pFrame)
{
    Process* pExplosion = sub_00508d0(pParams, pFrame, false);
    if (pExplosion && Unk_InNetGame())
        Unk_SendEmpty(NULL, 0, 0x68a37889, pExplosion->m_pHandle, pExplosion->field_8c);
}

static inline EntitySpawner* Unk_SpawnerOf(CarryObject* p)
{
    EntitySpawner* pSpawner = (EntitySpawner*)p->vf_138();
    return pSpawner ? pSpawner : sub_07a0730(g_1524a70.field_48, p->field_608);
}

// Property of a spawner as an id, 0 without the property.
static inline StringId32 Unk_PropertyId(const EntitySpawner* pSpawner, StringId32 key)
{
    const StringId32 def = 0;
    const Unk_EntityDbValue* v = sub_079ea80(pSpawner->m_pProps, key);
    return v ? sub_079eba0(v, &def) : 0;
}

static inline void Unk_SetHandle(Unk_ProcessHandle& h, const Process* p)
{
    h.m_pRec = Unk_RecOf(p);
    h.m_id = Unk_PidOf(p);
}

// @func 0x002c70f0
// Per-frame update: break (spawn the broken object, notify, explode, die) when m_f1 is set.
void CarryObject::vf_340()
{
    if (m_f1) {
        const Locator loc = m_boundFrame.GetLocatorWs();
        Unk_SpawnInfo_14ed1f0 info(0x8b7d6f1a, g_1769bb0.field_c0, (void*)&loc);
        EntitySpawner* pSpawner = (EntitySpawner*)vf_138();
        if (!pSpawner && field_608 != 0)
            pSpawner = sub_07a0730(g_1524a70.field_48, field_608);
        if (pSpawner) {
            info.field_60 = StringToStringId(*field_600 ? field_600 : pSpawner->m_artGroup, true);
            pSpawner->m_flags |= 4;
            Process* pBroken = sub_0a80bb0(&info, NULL);
            if (pBroken && pSpawner->m_pLevel)
                sub_0a7f3f0(pBroken, pSpawner->m_pLevel);
            const StringId32 notifyId = Unk_PropertyId(pSpawner, 0x4148efe1);
            if (notifyId != 0) {
                Process* pNotify = sub_0a7a3d0(&g_1769bb0, notifyId);
                Unk_SendEmpty(NULL, 0, 0x98d727ce, Unk_RecOf(pNotify), Unk_PidOf(pNotify));
            }
            if (Unk_Def(this)->field_60 && *Unk_Def(this)->field_60) {
                Unk_ExplosionParams params;
                params.field_00 = StringToStringId(Unk_Def(this)->field_60, true);
                params.field_04 = 0x791174b5;
                params.field_10 = m_boundFrame;
                params.field_e0 = 2;
                Unk_SetHandle(params.field_e8, this);
                Unk_SetHandle(params.field_f8, this);
                Unk_SetHandle(params.field_108, this);
                Unk_Explode(&params, &m_boundFrame);
            }
            sub_0a7f5b0(this);
        }
    }
    if (field_500)
        *(float*)((U8*)field_500 + 0x174) = g_1520a00 * g_151a4bc;
    NdGameObject::vf_340();
    if (m_pSsAnimateCtrl && sub_07dcc00(this)) {
        Unk_SsAnimateSimple* pAnim = *m_pSsAnimateCtrl;
        if (Unk_AnimDriven(pAnim))
            pAnim->sub_0772640(this);
    }
    if ((!sub_0a7f180(this, 0xc82fa912) || (Unk_Flags() & 2)) && sub_07e29c0(this))
        m_flags |= 0x400000;
    else
        m_flags &= ~0x400000;
    m_f7 = 1;
}

// @func 0x002c7630
void CarryObject::vf_a0()
{
    const Unk_Vec4 pos = Unk_PositionWs(this);
    sub_07fe830(sub_07e29c0(this), &field_530, &pos, this, 0, 0.0f, 0.009999999776482582f);
    field_530 = pos;
}

// @func 0x002c76a0
void CarryObject::vf_350()
{
    RigidBody* pBody = (RigidBody*)m_body;
    if (Unk_DropRequest() != 0) {
        if (m_pSsAnimateCtrl) {
            Unk_SsAnimateSimple* pAnim = *m_pSsAnimateCtrl;
            if (Unk_AnimDriven(pAnim) && m_f20)
                pAnim->sub_07725b0(sub_07dcc00(this));
        }
        m_f20 = 0;
        sub_02c65f0();
    } else if (sub_0909540(pBody) == 0 || sub_0909540(pBody) == 2) {
        if (!m_pSsAnimateCtrl || !Unk_AnimDriven(*m_pSsAnimateCtrl)) {
            Locator loc;
            GetGameLocatorWs(pBody, &loc, 0);
            sub_090b4b0(pBody, &loc);
        }
    }
    field_6c0 = m_boundFrame.GetLocatorWs();
    if (Unk_Flags() & 2)
        sub_02c77b0();
    NdRigidBodyObject::vf_350();
}

static inline void* Unk_Hud(I32 screen) { return g_15ff120 + screen * 0x5f0; }

// Marker half a metre above the object on a screen's HUD.
static inline void Unk_DrawMarker(CarryObject* p, void* pHud, float t)
{
    const U32 id = p->vf_190();
    const U32 icon = p->field_658;
    const Unk_Vec4 pos(_mm_add_ps(_mm_setr_ps(0.0f, 0.5f, 0.0f, 0.5f), p->m_boundFrame.GetLocatorWs().m_pos.m));
    sub_06127b0(pHud, id, icon, &pos, 0, 0, t);
}

// Elapsed part of the pick-up / drop started by sub_02c94a0.
static inline float Unk_PickupFraction(const CarryObject* p)
{
    const I32 start = p->field_660;
    const float elapsed = (float)(g_156a480->field_250 - start) / 300.0f;
    const float total = (float)p->field_664 / 300.0f - (float)start / 300.0f;
    return elapsed / total;
}
static inline float Unk_Clamp01(float x)
{
    return _mm_cvtss_f32(_mm_max_ps(_mm_min_ps(_mm_set1_ps(x), _mm_set1_ps(1.0f)), _mm_setzero_ps()));
}

struct Unk_StandMarkerArgs   // parameter block of the walk callback 0x2c8610
{
    I32        m_screen;
    I32        m_team;
    StringId32 m_carryType;
};
static bool sub_02c8610(Process* pProcess, void* pData);

// @func 0x002c77b0
// Network games: markers of the object (and of the matching stands) on the HUD of each screen.
void CarryObject::sub_02c77b0()
{
    if (!Unk_InNetGame())
        return;
    EntitySpawner* pSpawner = Unk_SpawnerOf(this);
    if (!pSpawner || Unk_PropertyId(pSpawner, 0x1d50437f) == 0)
        return;
    if (field_65c > -1.0f) {   // only while some player is near
        I32 i = 0;
        for (; i < 8; i++) {
            Unk_NetPlayerTracker* t = sub_03ec900(g_15d5d40, i);
            if (!t || !t->vf_20(false) || sub_0384e30(t))
                continue;
            NdLocatableObject* p = (NdLocatableObject*)Unk_ProcessFromHandle(t->field_08, t->field_10);
            if (!p)
                continue;
            const __m128 radiusSq = _mm_set1_ps(field_65c * field_65c);
            const __m128 pos = p->m_boundFrame.GetLocatorWs().m_pos.m;
            const __m128 d = _mm_sub_ps(m_boundFrame.GetLocatorWs().m_pos.m, pos);
            if (_mm_movemask_ps(_mm_sub_ps(radiusSq, UnkV_Dot3(d, d))) == 0)
                break;
        }
        if (i == 8)
            return;
    }
    I64 screen = 0;
    do {
        Unk_NetPlayerTracker* pTracker = GetMeNetPlayerTracker(g_15d5d40, (U32)screen);
        if (pTracker) {
            void* pHud = Unk_Hud((I32)screen);
            const I32 team = field_634;
            I32 carrierTeam = -1;
            bool mine = false;
            if (field_668 != 0) {
                Unk_NetPlayerTracker* pCarrier = sub_03f1850(g_15d5d40, field_668);
                if (pCarrier) {
                    carrierTeam = pCarrier->field_214;
                    mine = pCarrier == pTracker;
                }
            }
            bool holding = false;
            if (m_f4) {
                Process* pPlayer = sub_049c950(Unk_ProcessFromHandle(pTracker->field_08, pTracker->field_10));
                if (pPlayer) {
                    void* pCtrl = *(void**)((U8*)pPlayer + 0x11a0);
                    holding = UNK_VCALL(CarryObject*, pCtrl, 0x40)(pCtrl) == this;
                }
            }
            if (field_634 >= 0) {
                if (!m_f4) {
                    if (team != pTracker->field_214 && (Unk_Flags() & 2))
                        Unk_DrawMarker(this, pHud, -1.0f);
                } else if (holding || (Unk_Flags() & 2)) {
                    Unk_DrawMarker(this, pHud, Unk_Clamp01(1.0f - Unk_PickupFraction(this)));
                }
            } else if (m_f5) {
                if (mine || (Unk_Flags() & 2))
                    Unk_DrawMarker(this, pHud, Unk_Clamp01(Unk_PickupFraction(this)));
            } else if (!mine) {
                Unk_DrawMarker(this, pHud, -1.0f);
            }
            if (mine && !m_f5) {
                Unk_StandMarkerArgs args;
                args.m_screen = (I32)screen;
                args.m_team = carrierTeam;
                EntitySpawner* pOwn = Unk_SpawnerOf(this);
                args.m_carryType = pOwn ? Unk_PropertyId(pOwn, 0x1d50437f) : 0;
                sub_0a7a750(&g_1769bb0, g_1769bb0.field_c0, sub_02c8610, &args);
            }
        }
        screen++;
    } while (screen < (((const U8*)g_156a488)[0x2ea1] ? 1 : 2));
}

// @func 0x002c7f30
// Explode (DC record +0x88) on behalf of p.
void CarryObject::sub_02c7f30(Process* p)
{
    if (p && p->field_30 == 0xa5a63e9b)
        sub_04f4bd0(g_15eed78, 1, 0x355d9d5b, 0);
    if (field_210 && *(const I32*)((const U8*)field_210 + 0x10) != 0) {
        Unk_RigidBodyData* pBodies = *(Unk_RigidBodyData**)((U8*)field_210 + 0x48);
        const Unk_Vec4 pos = m_boundFrame.GetLocatorWs().m_pos;
        const Unk_Vec4 v(_mm_set1_ps(20.0f));
        sub_0947cb0(pBodies, &pos, &v);
    }
    BoundFrame frame(m_boundFrame);
    const float dx = (sub_0104b10() - 0.5f) * 0.20000000298023224f;
    const float dz = (sub_0104b10() - 0.5f) * 0.20000000298023224f;
    frame.sub_0a7c000(Unk_Vec4(_mm_add_ps(_mm_setr_ps(dx, 0.0f, dz, 0.0f), frame.GetLocatorWs().m_pos.m)));

    Unk_ExplosionParams params;
    params.field_00 = Unk_Def(this)->m_explosionId;
    params.field_04 = 0x08be7587;
    params.field_10 = frame;
    params.field_e0 = 2;
    Unk_SetHandle(params.field_e8, this);
    Unk_SetHandle(params.field_f8, this);
    Unk_SetHandle(params.field_108, p);
    params.field_128_3 = field_500 ? *(const float*)((const U8*)field_500 + 0x170) > 0.0f : false;
    Unk_Explode(&params, &frame);
}

// @func 0x002c8300
// Probe of radius 0.1 from *pFrom to *pTo, both raised 0.1 m: *pHit tells whether something is in
// between; true when nothing is or the points are less than 1.8 m apart.  this is not read.
bool CarryObject::sub_02c8300(const Unk_Vec4* pFrom, const Unk_Vec4* pTo, bool* pHit)
{
    const __m128 lift = _mm_setr_ps(0.0f, 0.10000000149011612f, 0.0f, 0.10000000149011612f);
    const __m128 d = _mm_sub_ps(pTo->m, pFrom->m);
    const float dist = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)));
    Unk_CarryProbeOut out;
    const Unk_Vec4 start(_mm_add_ps(pFrom->m, lift));
    const __m128 end = _mm_add_ps(pTo->m, lift);
    sub_0923d00("", 0, "");
    const Unk_Vec4 dir(_mm_sub_ps(end, start.m));
    Unk_ProbeFilter28 filter;
    Unk_FillFilter(&filter, 0x10001a, NULL);
    const float hit = _SimpleProbe(&start, &dir, &out, &filter, 0.10000000149011612f, false, 0, 0.0f);
    const bool isNear = 1.7999999523162842f > dist;
    *pHit = hit >= 0.0f;
    return isNear | !(hit >= 0.0f);
}

// @func 0x002c8480
// Something (layers 0xc0) is between pFrom and *pTo, both raised 0.1 m.  this is not read.
bool CarryObject::sub_02c8480(NdLocatableObject* pFrom, const Unk_Vec4* pTo)
{
    const __m128 lift = _mm_setr_ps(0.0f, 0.10000000149011612f, 0.0f, 0.10000000149011612f);
    Unk_CarryProbeOut out;
    const Unk_Vec4 start(_mm_add_ps(lift, pFrom->m_boundFrame.GetLocatorWs().m_pos.m));
    const __m128 end = _mm_add_ps(lift, pTo->m);
    sub_0923d00("", 0, "");
    const Unk_Vec4 dir(_mm_sub_ps(end, start.m));
    Unk_ProbeFilter28 filter;
    Unk_FillFilter(&filter, 0xc0, NULL);
    return _SimpleProbe(&start, &dir, &out, &filter, 0.10000000149011612f, false, 0, 0.0f) >= 0.0f;
}

// @func 0x002c85a0
U32 CarryObject::sub_02c85a0()
{
    EntitySpawner* pSpawner = Unk_SpawnerOf(this);
    U32 result = 0;
    if (pSpawner) {
        // The default sits in an 8-byte slot at rbp-0x10 [V 0x2c85d4].  UNRESOLVED: its type.
        struct { StringId32 id; U32 unk; } def;
        def.id = 0;
        const Unk_EntityDbValue* v = sub_079ea80(pSpawner->m_pProps, 0x1d50437f);
        if (v)
            result = sub_079eba0(v, &def.id);
    }
    return result;
}

// @func 0x002c8610
// Walk callback of sub_02c77b0: marker on a CarryObjectStand (carry-object-stand.cpp: +0x40c
// carry type, +0x410 team, +0x414 icon) that takes this kind of object for the carrier's team.
static bool sub_02c8610(Process* pProcess, void* pData)
{
    const Unk_StandMarkerArgs* pArgs = (const Unk_StandMarkerArgs*)pData;
    const U8* pStand = (const U8*)pProcess;
    if (pProcess->field_30 != 0x738bd683 || *(const I32*)(pStand + 0x410) != pArgs->m_team ||
        *(const U32*)(pStand + 0x40c) != pArgs->m_carryType)
        return true;
    Unk_NetPlayerTracker* pTracker = GetMeNetPlayerTracker(g_15d5d40, pArgs->m_screen);
    if (!pTracker)
        return true;
    const U32 userId = pProcess->field_a8;
    if (!sub_0411a30(&g_15deb40, userId, pTracker->vf_00(), 0))
        return true;
    const U32 id = pProcess->field_a8;
    const U32 icon = *(const U32*)(pStand + 0x414);
    void* pHud = Unk_Hud(pArgs->m_screen);
    const Locator loc = ((NdLocatableObject*)pProcess)->m_boundFrame.GetLocatorWs();
    const Unk_Vec4 pos = loc.m_pos;
    sub_06127b0(pHud, id, icon, &pos, 0, 0, -1.0f);
    return true;
}

// @func 0x002c8700
U32 CarryObject::sub_02c8700()
{
    if (sub_0a7f180(this, 0xc8d65d10) && field_570)
        return ((Unk_NetSimpleSnapshot*)field_570)->vf_28();
    return 0xffffffff;
}

// @func 0x002c8740
U32 CarryObject::vf_190()
{
    EntitySpawner* pSpawner = (EntitySpawner*)vf_138();
    return pSpawner ? pSpawner->m_nameId : field_608;
}

// Process of the sender of an event.
static inline Process* Unk_Sender(const Unk_Event* pEvent)
{
    return Unk_ProcessFromHandle(pEvent->m_senderRec, pEvent->m_senderPid);
}

// Parameter i of an event, the empty value past the end.
static inline const Unk_BoxedValue* Unk_Param(const Unk_Event* pEvent, I32 i)
{
    return pEvent->m_numParams > i ? &pEvent->m_params[i] : &g_17697c0;
}
static inline U32 Unk_ParamU32(const Unk_Event* pEvent, I32 i) { return (U32)Unk_Param(pEvent, i)->m_value; }
static inline float Unk_ParamF32(const Unk_Event* pEvent, I32 i) { return *(const float*)&pEvent->m_params[i].m_value; }
static inline const BoundFrame* Unk_ParamFrame(const Unk_Event* pEvent, I32 i)
{
    return (const BoundFrame*)Unk_AsBoxed(Unk_Param(pEvent, i))->GetPointer();
}

static inline void Unk_PushParamI32(Unk_Event* pEvent, I32 value)
{
    RECON_ASSERT(pEvent->m_numParams < 0x40, "m_numParams < kMaxFixedParams",
                 "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/../../shared/src\\ndlib/process/event.h", "PushParam", 0xb8);
    Unk_BoxedValue& v = pEvent->m_params[pEvent->m_numParams];
    *(I32*)&v.m_value = value;
    v.m_type = 2;
    pEvent->m_numParams++;
}

// Tell the scripts that the object changed hands [I].
static inline void Unk_BroadcastCarried(CarryObject* p)
{
    Unk_BoxedValue v0, v1, v2, v3;
    *(U32*)&v0.m_value = p->vf_d0();
    v0.m_type = 3; v1.m_type = 0; v2.m_type = 0; v3.m_type = 0;
    v1.m_value = 0; v2.m_value = 0; v3.m_value = 0;
    sub_0777390(&g_1642b90, 0xbe62ad4c, &v0, &v1, &v2, &v3);
}

// @func 0x002c8770
void CarryObject::vf_78(Unk_Event* pEvent)
{
    const Unk_Vec4 up(_mm_setr_ps(0.0f, 1.0f, 0.0f, 1.0f));
    switch (pEvent->m_message) {
    case 0x58d035eb:   // place (optional frame) and come to rest
        if (sub_0a7f180(this, 0x8957b53b) || sub_0a7f180(this, 0xe27caa84))
            return;
        if (pEvent->m_numParams == 1) {
            BoundFrame frame(*Unk_ParamFrame(pEvent, 0));
            sub_07cddc0(frame);
        }
        vf_58();
        return;

    case 0x0539335e: {   // attacked: explode
        if (!(Unk_Flags() & 1))
            break;
        const Unk_NetAttack* pAttack = sub_003dd90(pEvent);
        if (pAttack) {
            Process* pAttacker = Unk_ProcessFromHandle(pAttack->m_attackerRec, pAttack->m_attackerId);
            if (Unk_InNetGame()) {
                Unk_Event ev;
                sub_00134e0(&ev, 0x9cdb9cea, Unk_RecOf(this), Unk_PidOf(this));
                if (pAttacker) {
                    if (pAttacker->field_30 == 0xf2c86c22) {
                        Unk_PushParamI32(&ev, *(const I32*)((const U8*)pAttacker + 0x1024));   // owner's member id [I]
                    } else if (pAttacker->field_30 == 0xa5a63e9b) {
                        Unk_NetPlayerTracker* pTracker = sub_03f42e0(g_15d5d40, pAttacker);
                        if (pTracker)
                            Unk_PushParamI32(&ev, pTracker->vf_00());
                    }
                }
                sub_03d88a0(&ev, field_a8, 0);
                sub_0a72680(&ev);
            }
            sub_02c7f30(pAttacker);
            return;
        }
        if (Unk_InNetGame()) {
            Unk_Event ev;
            sub_00134e0(&ev, 0x9cdb9cea, m_pHandle, field_8c);
            Unk_NetPlayerTracker* pTracker = sub_03f42e0(g_15d5d40, Unk_Sender(pEvent));
            if (pTracker)
                Unk_PushParamI32(&ev, pTracker->vf_00());
            sub_03d88a0(&ev, field_a8, 0);
            sub_0a72680(&ev);
        }
        Process* p;
        if (UNK_VCALL(const U8*, this, 0x4b8)(this)) {
            const U8* pAttached = UNK_VCALL(const U8*, this, 0x4b8)(this);
            p = Unk_FromPair(*(const Unk_HandlePair*)(pAttached + 8));
        } else {
            p = sub_02c1f90();
        }
        sub_02c7f30(p);
        return;
    }

    case 0x7fd793ac: m_f22 = 0; return;
    case 0x42748187: m_f22 = 1; return;
    case 0x017d011c: m_f21 = 1; return;
    case 0x01cf8318: m_f21 = 0; return;
    case 0x18f45f90: m_f15 = 0; return;
    case 0xb56a6af6: m_f18 = 1; return;
    case 0x99310dfe: m_f20 = 1; return;

    case 0x88432cd0:
        m_f15 = 1;
        if (pEvent->m_numParams > 0) {
            m_f15 = 1;
            m_f16 = 1;
            BoundFrame frame(*Unk_ParamFrame(pEvent, 0));
            field_dc0 = frame.GetLocatorWs();
        }
        return;

    case 0x28dcc05a:   // dropped, outside the carried states
        if (!Unk_InNetGame())
            return;
        field_668 = 0;
        g_15deb40.SetLocked(field_a8, false);
        sub_0421260(sub_02c1f90(), this, 0);
        return;

    case 0xccbc8ae1:   // network position (time, frame, member id)
        if (sub_0a7f180(this, 0xc8d65d10))
            return;
        if (pEvent->m_numParams == 3) {
            const float t = Unk_ParamF32(pEvent, 0);
            BoundFrame frame(*Unk_ParamFrame(pEvent, 1));
            ((Unk_NetSimpleSnapshot*)field_570)->vf_00(frame, Unk_ParamU32(pEvent, 2), t);
        }
        vf_668();
        return;

    case 0x75a9eee5: {   // kill the object of a member
        const U32 id = Unk_ParamU32(pEvent, 0);
        if (field_668 == id || sub_02c8700() == id)
            sub_0a7f5b0(this);
        return;
    }

    case 0x9cdb9cea: {   // network: explode, parameter 0 the member responsible
        if (!(Unk_Flags() & 1))
            return;
        Process* p = NULL;
        if (pEvent->m_numParams == 1 && Unk_InNetGame()) {
            Unk_NetPlayerTracker* pTracker = sub_03f1850(g_15d5d40, (U32)pEvent->m_params[0].m_value);
            if (pTracker)
                p = Unk_ProcessFromHandle(pTracker->field_08, pTracker->field_10);
        }
        sub_02c7f30(p);
        return;
    }

    case 0x42aba5e0:   // picked up by a member
        sub_0c84ff0(0x16, 1);
        sub_0c84ff0(0x16, 0);
        field_668 = Unk_ParamU32(pEvent, 0);
        field_634 = -1;
        Unk_BroadcastCarried(this);
        vf_658();
        return;

    case 0x7688b57d: {   // drop, optionally towards a frame
        const Unk_Vec4 pos(_mm_add_ps(m_boundFrame.GetLocatorWs().m_pos.m, up.m));
        m_f3 = 1;
        if (pEvent->m_numParams > 0) {
            const Unk_BoxedValue* pParam = pEvent->m_numParams > 1 ? &pEvent->m_params[1] : g_1512a38;
            field_580 = *(const BoundFrame*)Unk_AsBoxed(pParam)->GetPointer();
        }
        field_540 = pos;
        Unk_DropRequest() = 1;
        return;
    }

    case 0x7c6968cc:   // carried by the NPC with the given id
    case 0x84dbd1a8: {
        const StringId32 id = Unk_ParamU32(pEvent, 0);
        {
            Unk_NpcManagerAccess2 access;
            const Unk_ProcessHandle h = sub_00d2090(access.m_pMgr, id);
            field_708.m_rec = h.m_pRec;
            field_708.m_pid = h.m_id;
        }
        vf_670();
        return;
    }

    case 0x60389c5e: {   // picked up
        field_6f0 = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
        m_f0 = 0;
        Unk_BroadcastCarried(this);
        sub_0908d70((RigidBody*)m_body, 0);
        sub_02c2830(this, Unk_Sender(pEvent));
        vf_658();
        return;
    }
    }
    NdRigidBodyObject::vf_78(pEvent);
}

// @func 0x002c9430
// Float property 0x4d180379 of the spawner, 0 without it.
float CarryObject::sub_02c9430()
{
    EntitySpawner* pSpawner = (EntitySpawner*)vf_138();
    if (!pSpawner) {
        pSpawner = sub_07a0730(g_1524a70.field_48, field_608);
        if (!pSpawner)
            return 0.0f;
    }
    const float def = 0.0f;
    const Unk_EntityDbValue* v = sub_079ea80(pSpawner->m_pProps, 0x4d180379);
    return v ? sub_079ebe0(v, &def) : 0.0f;
}

// @func 0x002c94a0
void CarryObject::sub_02c94a0(bool pickup, const I32* pStart, const I32* pEnd)
{
    m_f4 = pickup;
    m_f5 = !pickup;
    field_660 = *pStart;
    field_664 = *pEnd;
}

// @func 0x002c9500
void CarryObject::sub_02c9500()
{
    m_f4 = 0;
    m_f5 = 0;
}

// @func 0x002c9510
I32 CarryObject::sub_02c9510()
{
    return Unk_ScriptPointerGet(&m_pDef) ? Unk_Def(this)->field_6c : 1;
}

// @func 0x002c9570
// Name: DetermineAvailability [string-evidence: assert function name].  -1 not available, 0 out
// of the normal reach, 1 available [I roles].
I32 Unk_CarryInteractControl::vf_08(const void* a, Unk_ProcessHandleRec* pRec, U32 id)
{
    CarryObject* pSelf = Unk_ToCarryObject(a);
    RECON_ASSERT(pSelf, "pSelf", CARRY_OBJECT_FILE, "DetermineAvailability", 0x8cf);
    void* pState = sub_0a7dd80(pSelf);
    if (pState && !Unk_StateAllowsInteract(pState))
        return NdInteractControl::vf_08(a, pRec, id);
    pSelf->m_f19 = 0;
    if (!pRec || id == 0)
        return -1;
    const Process* pOwner = *(Process* const*)((const U8*)pRec + 8);
    if (!pOwner || pOwner->field_8c != id)
        return -1;
    if (!sub_07ae640())
        return -1;
    NdLocatableObject* pPlayer = (NdLocatableObject*)sub_049c950(Unk_ProcessFromHandle(pRec, id));
    if (pPlayer && !sub_04add40(pPlayer))
        return -1;
    if (Unk_InNetGame() && (pSelf->Unk_Flags() & 2)) {
        if (!pPlayer)
            return -1;
        if (sub_03f42e0(g_15d5d40, pPlayer)->field_214 == pSelf->field_634)
            return -1;
    }
    if (pSelf->m_f13)
        return -1;
    if (pSelf->Unk_Flags() & 0x20)
        return 0;

    // From here pPlayer is used without a test (the code above lets NULL through).
    if (Unk_IsLadderOrPlank(pSelf)) {
        if (!g_15f5110[0x2d1] && (sub_0649970() == 3 || sub_0649970() == 4))
            return -1;
        const I32 kind = pSelf->sub_02cd740();
        Unk_CarryQuery query;
        if (!query.Ask(pPlayer, pSelf))
            return -1;
        if (!pSelf->sub_02d0950(pPlayer, &query.m_loc1))
            return -1;
        if (!pSelf->m_f22 && pSelf->sub_02d0200(pPlayer))
            return -1;
        if (pSelf->sub_02d0500(pPlayer, kind, query.field_0))
            return -1;
        const Unk_Vec4 target = query.m_loc1.m_pos;
        if (pSelf->sub_02d0640(pPlayer, kind, query.field_1, &target))
            return -1;
        if (pSelf->sub_02c8480(pPlayer, &query.m_loc0.m_pos))
            return -1;
    }

    // Nearest grab joint (horizontally) inside the reach window.
    Locator aLoc[kMaxGrabJoints];
    U32 aJoint[kMaxGrabJoints];
    const Unk_Vec4 playerPos = pPlayer->m_boundFrame.GetLocatorWs().m_pos;
    const I32 count = pSelf->sub_02c20d0(aLoc, aJoint, kMaxGrabJoints, &playerPos);
    if (count <= 0)
        return -1;
    __m128 best = aLoc[0].m_pos.m;
    __m128 bestDistSq = _mm_set1_ps(3.4028234663852886e+38f);
    bool found = false;
    for (I32 i = 0; i < count; i++) {
        const __m128 pos = aLoc[i].m_pos.m;
        if (pSelf->sub_02ce250(1, Unk_LaneY(pos) - Unk_LaneY(playerPos.m))) {
            const __m128 distSq = Unk_DistSqXZ(_mm_sub_ps(pos, playerPos.m));
            if (UnkV_AllTrue(_mm_cmplt_ps(distSq, bestDistSq))) {
                best = pos;
                bestDistSq = distSq;
                found = true;
            }
        }
    }
    if (!found)
        return -1;

    const Unk_Vec4 now = pPlayer->m_boundFrame.GetLocatorWs().m_pos;
    const __m128 d = _mm_sub_ps(best, now.m);
    if (pSelf->Unk_Flags() & 0x20000) {                          // +0x51a bit 1 [V 0x2c9b1f]
        const Unk_Vec4 joint(best);
        bool hit;
        if (!pSelf->sub_02c8300(&now, &joint, &hit))
            return -1;
    }
    if (Unk_IsLadderOrPlank(pSelf) && UNK_VCALL(bool, pPlayer, 0x3d8)(pPlayer)) {
        pSelf->m_f19 = 1;
        return 0;
    }
    if (Unk_IsLadderOrPlank(pSelf) && pSelf->sub_02ce250(0, Unk_LaneY(d)))
        return 1;
    const float dy = Unk_LaneY(d);
    if (dy > -0.5f && dy < 1.5f)
        return 1;
    pSelf->m_f19 = 1.7000000476837158f <= dy && Unk_IsLadderOrPlank(pSelf);
    return 0;
}

// @func 0x002c9f30
void* CarryObject::sub_02c9f30()
{
    return Unk_ScriptPointerGet(&m_pDef) ? Unk_Def(this)->field_70 : NULL;
}

// @func 0x002c9f90
bool CarryObject::sub_02c9f90()
{
    return Unk_ScriptPointerGet(&m_pDef) ? Unk_Def(this)->field_6c == 0 : false;
}

// @func 0x002c9ff0
U32 CarryObject::vf_80()
{
    return 0x120;
}

// @func 0x002ca000
// Script native "get-carry-object-type" (object): type id of its DC record, 0 for another process.
static Unk_ScriptValue sub_02ca000(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    Process* p = it.sub_0812890(g_1520710, g_1520714);
    U32 result = 0;
    if (p && Unk_TypeRecordIsA(p->field_38, g_158b818))
        result = ((CarryObject*)p)->sub_02c3f20();
    Unk_ScriptValue value;
    value.m_u64 = result;
    return value;
}

// @func 0x002ca0e0
static void* CarryObject_Factory(void*, void* pMem)
{
    return new (pMem ? pMem : operator new(sizeof(CarryObject))) CarryObject;
}

// ---------------------------------------------------------------------------
// States.  The classes are used by this TU only, so they are declared here.  Every state adds
// slot +0x38: interaction allowed in this state.  Active, PhysicsMove, NetMove and the two probe
// states are 0x120 bytes, Carried and NpcCarry 0x18.
// ---------------------------------------------------------------------------
class CarryObject::Active : public NdRigidBodyObject::Active        // vtable 0x14a2160
{
public:
    Active() { sub_0935bc0((Unk_CastJob*)m_castJob); }              // inlined into the factories [V]
    virtual ~Active();                                              // 0x2ca850 / 0x2ca880
    virtual void OnEvent(Unk_Event* pEvent);                        // 0x2ca8c0
    virtual void Enter();                                           // 0x2caa50
    virtual void Exit();                                            // 0x2cab10
    virtual void Update();                                          // 0x2cab70
    virtual bool vf_38() { return true; }                           // 0x2cac10
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x2ca110

    CarryObject* Owner() { return (CarryObject*)m_pOwner; }

    alignas(16) U8 m_castJob[0xf0];   // +0x20 [V] ray-cast job (never kicked by this TU)
    U32            field_110;         // +0x110 [V] 0 (Enter)
};

class CarryObject::Carried : public NdRigidBodyObject::Active       // vtable 0x14a21b0
{
public:
    virtual ~Carried();                                             // 0x2cac20 / 0x2cac30
    virtual void OnEvent(Unk_Event* pEvent);                        // 0x2cac50
    virtual void Enter();                                           // 0x2cb050
    virtual void Exit();                                            // 0x2cb1e0
    virtual void Update();                                          // 0x2cb230
    virtual bool vf_38() { return true; }                           // 0x2cac10 (shared)
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x2ca160
};

class CarryObject::PhysicsMove : public CarryObject::Active         // vtable 0x14a2200
{
public:
    PhysicsMove() : field_114(0) {}
    virtual ~PhysicsMove();                                         // 0x2cb2a0 / 0x2cb2d0
    virtual void Enter();                                           // 0x2cb310
    virtual void Exit();                                            // 0x2cb390
    virtual void Update();                                          // 0x2cb400
    virtual bool vf_38();                                           // 0x2cb870
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x2ca1a0

    I32   field_114;   // +0x114 [V] frame counter of the object's clock at Enter / Exit
    float field_118;   // +0x118 [V] time of the next network position update
    U8    field_11c;   // +0x11c [V] water splash done
};

class CarryObject::NetMove : public CarryObject::Active             // vtable 0x14a2250
{
public:
    virtual ~NetMove();                                             // 0x2cb920 / 0x2cb950
    virtual void OnEvent(Unk_Event* pEvent);                        // 0x2cb990
    virtual void Enter();                                           // 0x2cba90
    virtual void Exit();                                            // 0x2cbad0
    virtual void Update();                                          // 0x2cbaf0
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x2ca210

    U8 field_114;      // +0x114 [V] final placement received: ignore the snapshots
};

class CarryObject::NpcCarry : public NdRigidBodyObject::Active      // vtable 0x14a22a0
{
public:
    virtual ~NpcCarry();                                            // 0x2cbbc0 / 0x2cbbd0
    virtual void OnEvent(Unk_Event* pEvent);                        // 0x2cbbf0
    virtual void Enter();                                           // 0x2cbc60
    virtual void Exit();                                            // 0x2cbd20
    virtual void Update();                                          // 0x2cbd50
    virtual bool vf_38() { return true; }                           // 0x2cac10 (shared)
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x2ca270
};

class CarryObject::ProbeForLean : public CarryObject::Active        // vtable 0x14a22f0
{
public:
    virtual ~ProbeForLean();                                        // 0x2cbec0 / 0x2cbef0
    virtual void OnEvent(Unk_Event* pEvent);                        // 0x2cbf30
    virtual void Enter();                                           // 0x2cbf40
    virtual void Exit();                                            // 0x2cc120
    virtual void Update();                                          // 0x2cc190
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x2ca2b0

    U32 field_114;     // +0x114 [V] step
};

class CarryObject::ProbeForPlaceAcrossGap : public CarryObject::Active   // vtable 0x14a2340
{
public:
    virtual ~ProbeForPlaceAcrossGap();                              // 0x2cc770 / 0x2cc7a0
    virtual void OnEvent(Unk_Event* pEvent);                        // 0x2cc7e0
    virtual void Enter();                                           // 0x2cc7f0
    virtual void Exit();                                            // 0x2cc840
    virtual void Update();                                          // 0x2cc8a0
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x2ca310

    U32 field_114;     // +0x114 [V] step
};

// @func 0x002ca110
Unk_ProcessStateObj* CarryObject::Active::StateFactory(const Unk_StateRecord* pRecord, void*)
{
    Active* s = new Active;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x002ca150
void CarryObject::vf_58()
{
    sub_0a802a0(this, &g_158b8c0);
}

// @func 0x002ca160
Unk_ProcessStateObj* CarryObject::Carried::StateFactory(const Unk_StateRecord* pRecord, void*)
{
    Carried* s = new Carried;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x002ca190
void CarryObject::vf_658()
{
    sub_0a802a0(this, &g_158b8e0);
}

// @func 0x002ca1a0
Unk_ProcessStateObj* CarryObject::PhysicsMove::StateFactory(const Unk_StateRecord* pRecord, void*)
{
    PhysicsMove* s = new PhysicsMove;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x002ca200
void CarryObject::vf_660()
{
    sub_0a802a0(this, &g_158b900);
}

// @func 0x002ca210
Unk_ProcessStateObj* CarryObject::NetMove::StateFactory(const Unk_StateRecord* pRecord, void*)
{
    NetMove* s = new NetMove;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x002ca260
void CarryObject::vf_668()
{
    sub_0a802a0(this, &g_158b920);
}

// @func 0x002ca270
Unk_ProcessStateObj* CarryObject::NpcCarry::StateFactory(const Unk_StateRecord* pRecord, void*)
{
    NpcCarry* s = new NpcCarry;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x002ca2a0
void CarryObject::vf_670()
{
    sub_0a802a0(this, &g_158b940);
}

// @func 0x002ca2b0
Unk_ProcessStateObj* CarryObject::ProbeForLean::StateFactory(const Unk_StateRecord* pRecord, void*)
{
    ProbeForLean* s = new ProbeForLean;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x002ca300
void CarryObject::vf_678()
{
    sub_0a802a0(this, &g_158b960);
}

// @func 0x002ca310
Unk_ProcessStateObj* CarryObject::ProbeForPlaceAcrossGap::StateFactory(const Unk_StateRecord* pRecord, void*)
{
    ProbeForPlaceAcrossGap* s = new ProbeForPlaceAcrossGap;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x002ca360
void CarryObject::vf_680()
{
    sub_0a802a0(this, &g_158b980);
}

// @func 0x002ca380 sym=_ZN23Unk_CarryObjectListenerD0Ev
// @func 0x002ca370 sym=_ZN23Unk_CarryObjectListenerD1Ev
Unk_CarryObjectListener::~Unk_CarryObjectListener()
{
}

// @func 0x002ca3a0 sym=_ZN24Unk_CarryInteractControlD0Ev
// @func 0x002ca390 sym=_ZN24Unk_CarryInteractControlD1Ev
Unk_CarryInteractControl::~Unk_CarryInteractControl()
{
}

inline Unk_CarryProbe::~Unk_CarryProbe() { sub_0927c10((Unk_CastJob*)m_job); }

// @func 0x002ca460 sym=_ZN11CarryObjectD0Ev
// @func 0x002ca3c0 sym=_ZN11CarryObjectD1Ev
// The grab joint list, the hit list and the snapshots are not freed here [V].
CarryObject::~CarryObject()
{
}

// @func 0x002ca510
U32 CarryObject::vf_d0()
{
    return vf_190();
}

// @func 0x002ca520
U64 CarryObject::vf_1e8()
{
    return (U64)(uintptr_t)&m_interactCtrl;
}

// @func 0x002ca530
// Inline in the original: the same body serves the vtables of every NdRigidBodyObject subclass.
U64 NdRigidBodyObject::vf_388()
{
    return (U64)(uintptr_t)m_body;
}

// @func 0x002ca540
bool CarryObject::vf_3e0()
{
    return (Unk_Flags() & 0x2000) != 0;
}

// @func 0x002ca550
bool CarryObject::vf_3e8()
{
    return (Unk_Flags() & 0x4000) ? true : m_f17;
}

// @func 0x002ca570
bool CarryObject::vf_3f0()
{
    return m_f8 || m_f18;
}

// @func 0x002ca590
bool CarryObject::vf_480(U64)
{
    return true;
}

// @func 0x002ca5a0
bool CarryObject::vf_588()
{
    return Unk_IsLadderOrPlank(this) ? !m_f21 : false;
}

// @func 0x002ca5f0
bool CarryObject::vf_688()
{
    return true;
}

inline Unk_CarryProbe::Unk_CarryProbe()
{
    m_pResults = NULL;
    m_pProbes = NULL;
    sub_0936f00((Unk_CastJob*)m_job);
    m_count = 0;
}

inline CarryObject::Unk_HandleList::Unk_HandleList()
{
    m_size = 0;
    m_allocSize = 4;
    m_data = (Unk_HandlePair*)operator new[](4 * sizeof(Unk_HandlePair));
}

// @func 0x002ca600 sym=_ZN11CarryObjectC1Ev
CarryObject::CarryObject()
{
    new (Unk_Listener()) Unk_CarryObjectListener;
    m_f7 = 0;
    m_f8 = 0;
    field_524 = 0;
    field_600 = NULL;
    field_610.m_rec = NULL;
    field_610.m_pid = 0;
    field_630 = 0;
    field_640 = 0;
    field_648 = 0;
    field_660 = 0;
    field_664 = 0;
    field_670.m_rec = NULL;
    field_670.m_pid = 0;
    m_pDef.m_ptr = NULL;
    m_pDef.m_loadCount = -1;
    m_pDef.m_id = 0;
    m_pDef.m_pInfo = NULL;
    field_6e0 = 0;
    field_708.m_rec = NULL;
    field_708.m_pid = 0;
}

// @func 0x002ca850 sym=_ZN11CarryObject6ActiveD1Ev
// @func 0x002ca880 sym=_ZN11CarryObject6ActiveD0Ev
CarryObject::Active::~Active()
{
    sub_0927c10((Unk_CastJob*)m_castJob);
}

// @func 0x002ca8c0
// Throw requests: 0xe8c76e33 at the frame in parameter 0, 0xc4d1af42 ahead [I].
void CarryObject::Active::OnEvent(Unk_Event* pEvent)
{
    CarryObject* p = Owner();
    sub_049c950(sub_07dbfd0(Unk_Sender(pEvent)));   // result unused [V]
    const __m128 zero = _mm_setzero_ps();
    if (pEvent->m_message == 0xe8c76e33) {
        const Unk_Vec4 pos(_mm_add_ps(zero, p->m_boundFrame.GetLocatorWs().m_pos.m));
        p->m_f3 = 1;
        if (pEvent->m_numParams > 0)
            p->field_580 = *Unk_ParamFrame(pEvent, 0);
        p->field_5e0 = zero;
        p->field_700 = 1;
        p->field_540 = pos;
        p->Unk_DropRequest() = 2;
    } else if (pEvent->m_message == 0xc4d1af42) {
        const Unk_Vec4 pos(_mm_add_ps(zero, p->m_boundFrame.GetLocatorWs().m_pos.m));
        p->m_f3 = 0;
        p->field_700 = 2;
        p->field_540 = pos;
        p->Unk_DropRequest() = 2;
    } else {
        Unk_ProcessStateObj::OnEvent(pEvent);
    }
}

// @func 0x002caa50
void CarryObject::Active::Enter()
{
    sub_07e9990(this);
    CarryObject* p = Owner();
    if (Unk_IsLadderOrPlank(p))
        p->sub_02ce8f0();
    else
        p->m_interactCtrl.sub_07af250(true, false);
    if (Unk_InNetGame()) {
        g_15deb40.SetLocked(p->field_a8, false);
        if (p->field_634 >= 0)
            p->field_630 = g_156a480->field_250;
    }
    p->field_d38 = 0;
    p->m_f2 = 0;
    field_110 = 0;
}

// @func 0x002cab10
void CarryObject::Active::Exit()
{
    sub_0935fc0((Unk_CastJob*)m_castJob);
    CarryObject* p = Owner();
    p->m_interactCtrl.sub_07af250(false, false);
    p->m_f6 = 0;
    p->m_f8 = 0;
}

// @func 0x002cab70
void CarryObject::Active::Update()
{
    CarryObject* p = Owner();
    NdRigidBodyObject::Active::Update();
    if (Unk_IsLadderOrPlank(p)) {   // usable again g_151a4c4 seconds after it was put down
        const Unk_ProcessFrames frames = p->vf_b0();
        if (!p->m_f6 || (float)frames.m_value / 300.0f > g_151a4c4)
            p->m_interactCtrl.sub_07af250(true, false);
    }
    Unk_Ctrl(p)->vf_00(p);
}

// @func 0x002cac10 sym=_ZN11CarryObject6Active5vf_38Ev

// @func 0x002cac20 sym=_ZN11CarryObject7CarriedD1Ev
// @func 0x002cac30 sym=_ZN11CarryObject7CarriedD0Ev
CarryObject::Carried::~Carried()
{
}

// @func 0x002cac50
void CarryObject::Carried::OnEvent(Unk_Event* pEvent)
{
    CarryObject* p = (CarryObject*)m_pOwner;
    switch (pEvent->m_message) {
    case 0x28dcc05a: {   // drop
        const bool b = pEvent->m_numParams > 0 ? *(const U8*)&pEvent->m_params[0].m_value != 0 : false;
        Unk_Vec4 pos = p->m_boundFrame.GetLocatorWs().m_pos;
        NdLocatableObject* pHolder = (NdLocatableObject*)p->sub_02c1f90();
        if (pHolder)
            pos = pHolder->m_boundFrame.GetLocatorWs().m_pos;
        p->field_540 = _mm_add_ps(pos.m, _mm_setr_ps(0.0f, 1.0f, 0.0f, 1.0f));
        p->Unk_DropRequest() = 1;
        if (b)
            sub_0a75080(&p->field_524, 0.5f);
        return;
    }
    case 0x150dcb2e: {   // throw (bool, frame, target velocity)
        Unk_Vec4 pos = p->m_boundFrame.GetLocatorWs().m_pos;
        NdLocatableObject* pPlayer = (NdLocatableObject*)sub_049c950(p->sub_02c1f90());
        if (pPlayer)
            pos = _mm_add_ps(pPlayer->m_boundFrame.GetLocatorWs().m_pos.m, _mm_setr_ps(0.0f, 1.5f, 0.0f, 1.5f));
        else
            pos = _mm_add_ps(pos.m, _mm_setr_ps(0.0f, 1.0f, 0.0f, 1.0f));
        p->m_f3 = pEvent->m_numParams > 0 ? *(const bool*)&pEvent->m_params[0].m_value : false;
        if (pEvent->m_numParams > 1) {
            p->field_580 = *Unk_ParamFrame(pEvent, 1);
            p->field_5e0 = _mm_setzero_ps();
            if (pEvent->m_numParams >= 3) {
                const __m128 v = ((const Unk_Vec4*)(uintptr_t)pEvent->m_params[2].m_value)->m;
                p->field_5e0 = UnkQ_InvRotate(p->field_580.GetLocatorWs().m_rot.m, v);
            }
        } else {
            p->field_5e0 = _mm_setzero_ps();
        }
        p->field_540 = pos;
        p->Unk_DropRequest() = 2;
        return;
    }
    case 0x5b61a893: {   // ladder / plank placement (TU 358); both locators are unused [V]
        p->m_boundFrame.GetLocatorWs();
        NdLocatableObject* pHolder = (NdLocatableObject*)p->sub_02c1f90();
        if (pHolder)
            pHolder->m_boundFrame.GetLocatorWs();
        p->sub_02d13f0();
        return;
    }
    case 0x8d35b4a5: {
        p->m_boundFrame.GetLocatorWs();
        NdLocatableObject* pHolder = (NdLocatableObject*)p->sub_02c1f90();
        if (pHolder)
            pHolder->m_boundFrame.GetLocatorWs();
        p->sub_02d1410();
        return;
    }
    case 0x3b4cacd2:   // network position (time, frame, member id): the carrier let go
        if (pEvent->m_numParams == 3) {
            const float t = Unk_ParamF32(pEvent, 0);
            BoundFrame frame(*Unk_ParamFrame(pEvent, 1));
            const U32 id = Unk_ParamU32(pEvent, 2);
            if (id == p->field_668) {
                ((Unk_NetSimpleSnapshot*)p->field_570)->vf_00(frame, id, t);
                p->vf_668();
            }
        }
        return;
    }
    Unk_ProcessStateObj::OnEvent(pEvent);
}

// Simple layer 0x7339d08c of the object: mode 1, time 0.
static inline void Unk_StopCarryLayer(CarryObject* p)
{
    Unk_AnimSimpleLayer* pLayer = sub_09f9d20(sub_07dcc00(p), 0x7339d08c);
    if (pLayer)
        sub_09c6e90((AnimLayer*)pLayer, 0.0f, 1);
}

// @func 0x002cb050
void CarryObject::Carried::Enter()
{
    CarryObject* p = (CarryObject*)m_pOwner;
    sub_07e9990(this);
    p->m_f6 = 1;
    p->field_698 = 0.0f;
    p->field_6a0 = p->m_boundFrame.GetLocatorWs();
    p->sub_02d1380(&p->field_6a0, p->field_d48);
    Unk_StopCarryLayer(p);
    if (Unk_InNetGame()) {
        Unk_NetPlayerTracker* pTracker = sub_03f1850(g_15d5d40, p->field_668);
        if (pTracker) {
            // Attached at once unless slot +0x18 of the tracker holds (local [I]) and the
            // process is not a 0xf2c86c22.
            const bool local = UNK_VCALL(bool, pTracker, 0x18)(pTracker);
            Process* pHolder = Unk_ProcessFromHandle(pTracker->field_08, pTracker->field_10);
            if (!local || (pHolder && pHolder->field_30 == 0xf2c86c22)) {
                p->m_f0 = 1;
                p->field_698 = 1.0f;
                sub_0908d70((RigidBody*)p->m_body, 0);
            }
        }
    }
    p->m_f2 = 0;
}

// @func 0x002cb1e0
void CarryObject::Carried::Exit()
{
    CarryObject* p = (CarryObject*)m_pOwner;
    if (Unk_InNetGame()) {
        p->field_668 = 0;
        g_15deb40.SetLocked(p->field_a8, false);
    }
    p->field_d48 = 0;
}

// @func 0x002cb230
void CarryObject::Carried::Update()
{
    CarryObject* p = (CarryObject*)m_pOwner;
    p->sub_02c5a90();
    if (p->m_f12)
        p->sub_02d1780();
    else if (!p->m_f2)
        p->sub_02c3860();
    Unk_Ctrl(p)->vf_00(p);
    NdRigidBodyObject::Active::Update();
}

// @func 0x002cb2a0 sym=_ZN11CarryObject11PhysicsMoveD1Ev
// @func 0x002cb2d0 sym=_ZN11CarryObject11PhysicsMoveD0Ev
CarryObject::PhysicsMove::~PhysicsMove()
{
}

static inline I32 Unk_FrameCounter(const Process* p) { return *(const I32*)((const U8*)p->field_b0 + 0x10); }
static inline float Unk_NetTime() { return (float)g_156a480->field_250 / 300.0f; }

// @func 0x002cb310
void CarryObject::PhysicsMove::Enter()
{
    sub_07e9990(this);
    CarryObject* p = Owner();
    field_114 = Unk_FrameCounter(p);
    field_11c = 0;
    if (Unk_InNetGame()) {
        sub_0421260(p->sub_02c1f90(), p, 1);
        field_118 = Unk_NetTime() + 0.10000000149011612f;
    }
}

// @func 0x002cb390
void CarryObject::PhysicsMove::Exit()
{
    CarryObject* p = Owner();
    // Q14: two calls (tail-merged), not one call with a selected argument [V 0x2cb3ac].
    if (p->Unk_Flags() & 0x10)
        sub_0909670((RigidBody*)p->m_body, 9);
    else
        sub_0909670((RigidBody*)p->m_body, 0xc);
    sub_07e0100(p, true);
    field_114 = Unk_FrameCounter(p);
    if (Unk_InNetGame())
        sub_0421570(p);
}

// @func 0x002cb400
void CarryObject::PhysicsMove::Update()
{
    CarryObject* p = Owner();
    RigidBody* pBody = (RigidBody*)p->m_body;
    Unk_Ctrl(p)->vf_00(p);
    if ((float)p->field_524 / 300.0f > 0.0f && sub_0a750e0(&p->field_524)) {
        p->field_524 = 0;
        sub_0909670(pBody, (p->Unk_Flags() & 0x10) ? 9 : 0xc);
    }
    // The buoyancy controller waits while the body still rises and the time is not over.
    if (p->field_6e4 > 0.0f && Unk_LaneY(sub_0909b20(pBody).m) > 0.0f) {
        p->field_6e4 -= GetProcessDeltaTime();
    } else {
        p->field_6e4 = 0.0f;
        if (p->field_500)
            sub_08f4010((Unk_FloatCtrl*)p->field_500);
    }
    if (!field_11c && p->field_500 && *(const float*)((const U8*)p->field_500 + 0x170) >= 0.0f) {
        field_11c = 1;
        const __m128 pos = p->m_boundFrame.GetLocatorWs().m_pos.m;
        const float depth = *(const float*)((const U8*)p->field_500 + 0x170) + -0.20000000298023224f;
        const Unk_Vec4 splash(_mm_add_ps(_mm_permute_ps(_mm_set_ss(depth), 0x11), pos));
        sub_06b6d70(&splash, 0xea86c8e0);
    }
    const Unk_Vec4 vel = sub_0909b20(pBody);
    sub_0909ab0(pBody);   // angular velocity, unused [V]

    bool driven = false;
    if (p->m_pSsAnimateCtrl) {   // keep the motion type in step with the animation
        driven = Unk_AnimDriven(*p->m_pSsAnimateCtrl);
        const I32 motion = sub_0909540(pBody);
        if (driven) {
            if (motion != 2) {
                sub_0904800(pBody, false);
                sub_0908d70(pBody, 2);
            }
        } else if (motion != 3) {
            Locator loc;
            GetGameLocatorWs(pBody, &loc, 0);
            sub_090b4b0(pBody, &loc);
            sub_0904800(pBody, false);
            sub_0908d70(pBody, 3);
        }
    }

    if (Unk_IsLadderOrPlank(p) && sub_0909540(pBody) == 3) {
        // Tip a falling ladder / plank: opposite impulses at the centre of mass [I] and half a
        // metre along the local -z axis from it.
        const Unk_Vec4 centre = sub_0a6cc10(pBody);
        const Locator loc = p->m_boundFrame.GetLocatorWs();
        const __m128 local = _mm_add_ps(UnkQ_InvRotate(loc.m_rot.m, _mm_sub_ps(centre.m, loc.m_pos.m)),
                                        _mm_setr_ps(0.0f, 0.0f, -0.5f, 0.0f));
        const Unk_Vec4 end(_mm_add_ps(loc.m_pos.m, UnkQ_Rotate(loc.m_rot.m, local)));
        const __m128 up = _mm_mul_ps(_mm_set1_ps(sub_0a6ca20(pBody)), _mm_setr_ps(0.0f, 1.0f, 0.0f, 1.0f));
        const Unk_Vec4 impulse(_mm_mul_ps(_mm_mul_ps(_mm_set1_ps(GetProcessDeltaTime()), up),
                                          _mm_set1_ps(0.15000000596046448f)));
        const Unk_Vec4 opposite(_mm_sub_ps(_mm_setzero_ps(), impulse.m));
        sub_090c2c0(pBody, &centre, &impulse);
        sub_090c2c0(pBody, &end, &opposite);
    }

    const bool moving = Unk_Dot3f(vel.m, vel.m) != 0.0f;
    const I32 frames = Unk_FrameCounter(p) - field_114;
    if (!driven && !moving && frames >= 0x97)
        p->vf_58();
    if (Unk_InNetGame()) {
        const float now = Unk_NetTime();
        if (now >= field_118) {
            sub_03d8f10(p);
            field_118 = now + 0.10000000149011612f;
        }
    }
    NdRigidBodyObject::Active::Update();
}

// @func 0x002cb870
bool CarryObject::PhysicsMove::vf_38()
{
    CarryObject* p = Owner();
    if (Unk_FrameCounter(p) - field_114 < 0x96)
        return false;
    const Unk_Vec4 vel = sub_0909b20((RigidBody*)p->m_body);
    // Q14: Dot3P reproduces the original's add operand order.
    return !(_mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3P(vel.m, vel.m))) > 1.0f);
}

// @func 0x002cb920 sym=_ZN11CarryObject7NetMoveD1Ev
// @func 0x002cb950 sym=_ZN11CarryObject7NetMoveD0Ev
CarryObject::NetMove::~NetMove()
{
}

// @func 0x002cb990
void CarryObject::NetMove::OnEvent(Unk_Event* pEvent)
{
    CarryObject* p = Owner();
    if (pEvent->m_message == 0x3b4cacd2) {
        if (pEvent->m_numParams == 3) {
            const float t = Unk_ParamF32(pEvent, 0);
            BoundFrame frame(*Unk_ParamFrame(pEvent, 1));
            // Q14: Read the third event parameter before fetching the snapshot receiver.
            const auto value = Unk_ParamU32(pEvent, 2);
            ((Unk_NetSimpleSnapshot*)p->field_570)->vf_00(frame, value, t);
        }
    } else if (pEvent->m_message == 0x58d035eb) {
        if (pEvent->m_numParams == 1) {
            BoundFrame frame(*Unk_ParamFrame(pEvent, 0));
            p->sub_07cddc0(frame);
        }
        field_114 = 1;
        p->vf_58();
    } else {
        Active::OnEvent(pEvent);
    }
}

// @func 0x002cba90
void CarryObject::NetMove::Enter()
{
    sub_07e9990(this);
    RigidBody* pBody = (RigidBody*)Owner()->m_body;
    sub_0904800(pBody, false);
    sub_0908d70(pBody, 2);
    field_114 = 0;
}

// @func 0x002cbad0
void CarryObject::NetMove::Exit()
{
    ((Unk_NetSimpleSnapshot*)Owner()->field_570)->vf_10();
}

// @func 0x002cbaf0
void CarryObject::NetMove::Update()
{
    NdRigidBodyObject::Active::Update();
    CarryObject* p = Owner();
    Unk_Ctrl(p)->vf_00(p);
    BoundFrame frame;
    Unk_NetSimpleSnapshot* pSnapshot = (Unk_NetSimpleSnapshot*)p->field_570;
    UNK_VCALL(void, pSnapshot, 0x20, Process*)(pSnapshot, p);   // vf_20; the shared header has no argument
    if (!field_114 && ((Unk_NetSimpleSnapshot*)p->field_570)->GetSnapshotLocator(&frame))
        p->sub_07cddc0(frame);
    p->sub_02c5a90();
    RigidBody* pBody = (RigidBody*)(uintptr_t)p->vf_388();
    if (pBody) {
        const Locator loc = p->m_boundFrame.GetLocatorWs();
        sub_090b4b0(pBody, &loc);
    }
}

// @func 0x002cbbc0 sym=_ZN11CarryObject8NpcCarryD1Ev
// @func 0x002cbbd0 sym=_ZN11CarryObject8NpcCarryD0Ev
CarryObject::NpcCarry::~NpcCarry()
{
}

// @func 0x002cbbf0
void CarryObject::NpcCarry::OnEvent(Unk_Event* pEvent)
{
    if (pEvent->m_message == 0x3b4cacd2)
        return;
    if (pEvent->m_message == 0x28dcc05a) {
        CarryObject* p = (CarryObject*)m_pOwner;
        const Unk_Vec4 pos(_mm_add_ps(p->m_boundFrame.GetLocatorWs().m_pos.m, _mm_setr_ps(0.0f, 1.0f, 0.0f, 1.0f)));
        p->sub_02c1f90();   // result unused [V]
        p->field_540 = pos;
        p->Unk_DropRequest() = 1;
        return;
    }
    Unk_ProcessStateObj::OnEvent(pEvent);
}

// @func 0x002cbc60
void CarryObject::NpcCarry::Enter()
{
    CarryObject* p = (CarryObject*)m_pOwner;
    sub_07e9990(this);
    p->field_698 = 1.0f;
    p->field_6f0 = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    Unk_StopCarryLayer(p);
    p->m_f0 = 1;
    sub_0908d70((RigidBody*)p->m_body, 0);
    p->m_f2 = 0;
    p->m_interactCtrl.sub_07af250(false, false);
    if (Unk_InNetGame()) {
        p->field_668 = 0;
        g_15deb40.SetLocked(p->field_a8, true);
    }
}

// @func 0x002cbd20
void CarryObject::NpcCarry::Exit()
{
    if (Unk_InNetGame()) {
        CarryObject* p = (CarryObject*)m_pOwner;
        p->field_668 = 0;
        g_15deb40.SetLocked(p->field_a8, false);
    }
}

// @func 0x002cbd50
void CarryObject::NpcCarry::Update()
{
    CarryObject* p = (CarryObject*)m_pOwner;
    p->sub_02c5a90();
    if (!p->m_f2)
        p->sub_02c3de0();
    if (p->m_interactCtrl.sub_07ae640())
        p->m_interactCtrl.sub_07af250(false, false);
    Unk_Ctrl(p)->vf_00(p);
    NdRigidBodyObject::Active::Update();
    Process* pNpc = Unk_FromPair(p->field_708);
    if (!pNpc || UNK_VCALL(bool, pNpc, 0x6c0)(pNpc))   // the NPC is gone, or its slot +0x6c0 (dead [I]): drop
        Unk_SendEmpty(NULL, 0, 0x28dcc05a, p->m_pHandle, p->field_8c);
}

// @func 0x002cbec0 sym=_ZN11CarryObject12ProbeForLeanD1Ev
// @func 0x002cbef0 sym=_ZN11CarryObject12ProbeForLeanD0Ev
CarryObject::ProbeForLean::~ProbeForLean()
{
}

static inline void Unk_ClearProbe(Unk_CarryProbe* p, I32 count)
{
    p->m_count = count;
    p->field_e4 = 0;
    p->field_e5 = 0;
    p->m_pResults = NULL;
    p->m_pProbes = NULL;
}

// Rotation by 180 degrees about y, applied on the right.
static inline __m128 Unk_TurnBack(__m128 q) { return UnkQ_Mul(q, _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f)); }

// @func 0x002cbf30
void CarryObject::ProbeForLean::OnEvent(Unk_Event* pEvent)
{
    Active::OnEvent(pEvent);
}

// @func 0x002cbf40
void CarryObject::ProbeForLean::Enter()
{
    CarryObject* p = Owner();
    field_114 = 0;
    p->field_d50 = Locator(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    p->field_550 = 0.0f;
    p->m_f10 = 0;
    p->m_f11 = 0;
    Unk_ClearProbe(&p->field_ae0, 0);
    Unk_ClearProbe(&p->field_9f0, 0);
    p->field_d70 = p->field_dbc;
    p->sub_02cd740();   // result unused [V]
    if (g_15f5110[0x27c]) {   // both results unused [V]
        p->m_boundFrame.GetLocatorWs();
        p->m_boundFrame.GetLocatorWs();
    }
    if (p->m_f14) {   // spawn key 0x5b960919: no probes, lean the way it was placed
        const Unk_Vec4 pos = p->m_boundFrame.GetLocatorWs().m_pos;
        const __m128 rot = p->m_boundFrame.GetLocatorWs().m_rot.m;
        p->m_f10 = 1;
        p->field_d50.m_pos = pos;
        p->field_d50.m_rot = Unk_TurnBack(rot);
        field_114 = 2;
    }
}

// @func 0x002cc120
void CarryObject::ProbeForLean::Exit()
{
    Active::Exit();
    CarryObject* p = Owner();
    p->field_db4 = p->field_db8;
}

// @func 0x002cc190
// Steps: two probes to either side of the lowest grab joint, the nearer wall decides the facing,
// then the probe of TU 515 for the height, then Active.
void CarryObject::ProbeForLean::Update()
{
    CarryObject* p = Owner();
    Unk_Ctrl(p)->vf_00(p);
    p->sub_02c5a90();
    if (p->field_d70 > 0) {
        p->field_d70--;
        Active::Update();
        return;
    }
    switch (field_114) {
    case 0: {
        const Locator loc = p->sub_02cfa10();
        p->m_f10 = 1;
        p->field_d50 = loc;
        Unk_CastProbe90 aProbe[2];
        memset(aProbe, 0, sizeof(aProbe));
        Unk_ClearProbe(&p->field_ae0, 2);
        p->field_ae0.m_pProbes = aProbe;   // left pointing at the stack [V]
        const __m128 start = _mm_add_ps(loc.m_pos.m, _mm_setr_ps(0.0f, 0.5f, 0.0f, 0.5f));
        const __m128 axis = Unk_AxisZ(loc.m_rot.m);
        const __m128 len = _mm_set1_ps(p->field_db4);
        aProbe[0].m_start = start;
        aProbe[0].m_dir = _mm_mul_ps(axis, len);
        aProbe[0].m_radius = 0.10000000149011612f;
        aProbe[1].m_start = start;
        aProbe[1].m_dir = _mm_mul_ps(_mm_sub_ps(_mm_setzero_ps(), axis), len);
        aProbe[1].m_radius = 0.10000000149011612f;
        U64 layers = p->field_ae0.field_e4 ? 0x10001a : 2;
        if (p->field_ae0.field_e5)
            layers |= 0xc0;
        sub_0929d40("", 0, "");
        Unk_ProbeFilter28 filter;
        Unk_FillFilter(&filter, layers, NULL);
        sub_092a4f0((Unk_CastJob*)p->field_ae0.m_job, (const Unk_CastProbe90*)p->field_ae0.m_pProbes,
                    p->field_ae0.m_count, &filter, 0, 1);
        if (g_15f5110[0x27c])
            sub_04f4190(&p->field_ae0, "TapFacing");
        break;
    }
    case 1: {
        Unk_CastJob* pJob = (Unk_CastJob*)p->field_ae0.m_job;
        if (sub_0937210(pJob)) {
            Unk_ClearProbe(&p->field_ae0, 2);
            Unk_CastProbe90 aResult[2];
            memset(aResult, 0, sizeof(aResult));
            p->field_ae0.m_pResults = aResult;   // left pointing at the stack [V]
            sub_092a5c0(pJob, aResult, p->field_ae0.m_count);
            const Unk_CastProbe90* pResults = (const Unk_CastProbe90*)p->field_ae0.m_pResults;
            const float front = pResults[0].field_30;
            const float back = pResults[1].field_30;
            bool flip = false;
            if (front > 0.0f && 0.0f > back) {
            } else if (0.0f > front && back > 0.0f) {
                flip = true;
            } else if (front > 0.0f && back > 0.0f) {
                flip = !(back > front);
            } else {
                static const char kMessage[] = "CarryObject %s: Could not find wall to lean on!\n";
                sub_0bedd70(kMessage, p->vf_30());
                sub_0c84610(6);
                sub_0c84a70(kMessage, p->vf_30());
                p->m_f11 = 1;
                p->vf_58();
            }
            if (flip)
                p->field_d50.m_rot = Unk_TurnBack(p->field_d50.m_rot.m);
            if (g_15f5110[0x27c])
                sub_04f4190(&p->field_ae0, "TapFacing");
        }
        break;
    }
    case 2: {
        const Locator loc = p->field_d50;
        sub_04f3fb0(&p->field_9f0, &loc);
        break;
    }
    case 3: {
        const Locator loc = p->field_d50;
        const Locator top = p->sub_02cf960();
        sub_04f41a0(&p->field_9f0, &loc, &top, &p->field_550);
        p->vf_58();
        break;
    }
    }
    field_114++;
    Active::Update();
}

// @func 0x002cc770 sym=_ZN11CarryObject22ProbeForPlaceAcrossGapD1Ev
// @func 0x002cc7a0 sym=_ZN11CarryObject22ProbeForPlaceAcrossGapD0Ev
CarryObject::ProbeForPlaceAcrossGap::~ProbeForPlaceAcrossGap()
{
}

// @func 0x002cc7e0
void CarryObject::ProbeForPlaceAcrossGap::OnEvent(Unk_Event* pEvent)
{
    Active::OnEvent(pEvent);
}

// @func 0x002cc7f0
void CarryObject::ProbeForPlaceAcrossGap::Enter()
{
    Active::Enter();
    CarryObject* p = Owner();
    field_114 = 0;
    Unk_ClearProbe(&p->field_bd0, 0);
    p->m_f9 = 0;
}

// @func 0x002cc840
void CarryObject::ProbeForPlaceAcrossGap::Exit()
{
    Active::Exit();
}

// @func 0x002cc8a0
void CarryObject::ProbeForPlaceAcrossGap::Update()
{
    CarryObject* p = Owner();
    Unk_Ctrl(p)->vf_00(p);
    p->sub_02c5a90();
    if (field_114 == 0) {
        const Unk_Vec4 pos = p->m_boundFrame.GetLocatorWs().m_pos;
        const Unk_Vec4 dir(Unk_AxisY(p->m_boundFrame.GetLocatorWs().m_rot.m));
        const float len = p->sub_02ce080();
        Unk_CastProbe90 aProbe[8];
        Unk_ClearProbe(&p->field_bd0, 8);
        memset(aProbe, 0, sizeof(aProbe));
        p->field_bd0.m_pProbes = aProbe;   // left pointing at the stack [V]
        SetupGapDetectionProbes(&p->field_bd0, &pos, &dir, len);
        if (g_15f5110[0x279])
            sub_04f4190(&p->field_bd0, "GapKick");
        field_114++;
    } else if (field_114 == 1) {
        if (sub_0937210((Unk_CastJob*)p->field_bd0.m_job)) {
            Unk_CastProbe90 aResult[8];
            Unk_ClearProbe(&p->field_bd0, 8);
            memset(aResult, 0, sizeof(aResult));
            p->field_bd0.m_pResults = aResult;   // left pointing at the stack [V]
            const float len = p->sub_02ce080();
            const Unk_Vec4 pos = p->m_boundFrame.GetLocatorWs().m_pos;
            const Unk_Vec4 dir(_mm_setzero_ps());
            const Locator identity(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
            Locator loc0 = identity, loc1 = identity, loc2 = identity;   // outputs unused [V]
            const I32 result = CheckGapDetectionResult(&p->field_bd0, &pos, &dir, 0, &loc0, &loc1, &loc2, len);
            if (result == 1 || result == 2)
                p->m_f9 = 1;
            if (g_15f5110[0x279])
                sub_04f4190(&p->field_bd0, "GapGather");
        }
        p->vf_58();
        field_114++;
    }
    Active::Update();
}

// @func 0x002ccc00 sym=_GLOBAL__sub_I_carry_object.cpp
// Static initialiser: the script native, type "CarryObject" (parent NdRigidBodyObject, 0x10000)
// and its seven states.
// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
struct Unk_158b810 { U32 m_value; Unk_158b810() : m_value(0) {} } s_158b810;   // UNRESOLVED
}  // namespace
static Unk_ScriptNativeRecord g_158b8a8;
static void RegisterTypes()
{
    RECON_REGISTER_NATIVE(g_158b8a8, "get-carry-object-type", sub_02ca000);
    static const char kName[] = "CarryObject";
    const StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0((Unk_TypeRecord*)g_158b818, (void*)kName, id, CarryObject_Factory, 0x10000,
                StringToStringId("NdRigidBodyObject", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, g_158b818, g_1520448);
    sub_001b9a0(&g_158b8c0, kName, "Active", CarryObject::Active::StateFactory, StringToStringId("Active", true), 6);
    sub_001b9a0(&g_158b8e0, kName, "Carried", CarryObject::Carried::StateFactory, StringToStringId("Carried", true), 5);
    sub_001b9a0(&g_158b900, kName, "PhysicsMove", CarryObject::PhysicsMove::StateFactory,
                StringToStringId("PhysicsMove", true), 4);
    sub_001b9a0(&g_158b920, kName, "NetMove", CarryObject::NetMove::StateFactory, StringToStringId("NetMove", true), 4);
    sub_001b9a0(&g_158b940, kName, "NpcCarry", CarryObject::NpcCarry::StateFactory, StringToStringId("NpcCarry", true), 4);
    sub_001b9a0(&g_158b960, kName, "ProbeForLean", CarryObject::ProbeForLean::StateFactory,
                StringToStringId("ProbeForLean", true), 4);
    sub_001b9a0(&g_158b980, kName, "ProbeForPlaceAcrossGap", CarryObject::ProbeForPlaceAcrossGap::StateFactory,
                StringToStringId("ProbeForPlaceAcrossGap", true), 4);
}
// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
struct Unk_Init356 { Unk_Init356() { RegisterTypes(); } } s_init356;
}  // namespace
