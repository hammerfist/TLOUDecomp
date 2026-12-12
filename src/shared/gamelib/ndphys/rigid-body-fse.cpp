// shared/src/gamelib/ndphys/rigid-body-fse.cpp (TU 925, 0x8e96d0..0x8eb00e, 19 functions).
// Reconstruction by o55-gphys-3.  Path from the assert file string.
//
// Frame-sync-end of game rigid bodies: pending changes recorded on a RigidBody (flags at +0xac)
// are pushed to its physics body (position / rotation through the world space, velocities,
// collision layer, material words), the physics body is queued on the activated entity list and
// motion-kind changes are queued on the motion change list.
//
// Names with image evidence (assert function names, string-evidence): ActivateEntity,
// HavokSetPositionAndSync, HavokSetPositionRotationAndSync, HavokSetTransformAndSync,
// FrameSyncEnd; ActivatedEntityList / MotionChangeList and their members from the assert
// expressions.  ActivateEntity is inlined in every caller in this TU.
//
// Velocity and transform updates at 0x8e9840..0x8ea28f reconstructed by physlead.
//
// The physics body fields are reached through offset helpers below (the shared Unk_HkRigidBody
// view in unk/ndphys.h is owned by another agent).
#include <math.h>
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/bound-frame.h"   // RigidBody, RigidBodyHandle
#include "unk/ndphys.h"
#include "unk/process.h"       // Unk_ProcessFromHandle

typedef uint8_t  U8;
typedef uint16_t U16;
typedef uint32_t U32;
typedef int32_t  I32;

#define FSE_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/ndphys/rigid-body-fse.cpp"

// ---- physics body fields (offsets [V], roles [I]) ----------------------------------------------

static inline void*& HkWorldOf(Unk_HkRigidBody* e) { return *(void**)((U8*)e + 0x10); }
static inline U8&     HkByte4a(Unk_HkRigidBody* e) { return *((U8*)e + 0x4a); }
static inline U32&    HkFilterInfo(Unk_HkRigidBody* e) { return *(U32*)((U8*)e + 0x4c); }
static inline void*   HkMotion(Unk_HkRigidBody* e) { return (U8*)e + 0x150; }
static inline I32     HkMotionType(Unk_HkRigidBody* e) { return *((U8*)e + 0x15c); }
static inline __m128  HkVec(Unk_HkRigidBody* e, U32 off) { return _mm_loadu_ps((const float*)((U8*)e + off)); }
static inline U16&    HkWord(Unk_HkRigidBody* e, U32 off) { return *(U16*)((U8*)e + off); }

// hkVector4::isOk3: no NaN in x, y, z.
static inline bool IsOk3(const __m128* v)
{
    return (_mm_movemask_ps(_mm_cmpunord_ps(_mm_setzero_ps(), *v)) & 7) == 0;
}

static inline __m128 HkNeg(__m128 v)
{
    return _mm_xor_ps(v, _mm_castsi128_ps(_mm_set1_epi32((int)0x80000000)));
}

static inline __m128 Splat3(__m128 v) { return _mm_permute_ps(v, 0xff); }

// v rotated by the inverse of unit quaternion q.
static inline __m128 HkRotateInverseDir(__m128 q, __m128 v)
{
    __m128 w2m = _mm_add_ps(HkNeg(g_1c06690[0x10]), Splat3(_mm_mul_ps(q, q)));
    __m128 r = _mm_add_ps(_mm_mul_ps(q, _mm_dp_ps(q, v, 0x7f)), _mm_mul_ps(v, w2m));
    __m128 c = _mm_sub_ps(_mm_mul_ps(_mm_permute_ps(v, 0xc9), _mm_permute_ps(q, 0xd2)),
                          _mm_mul_ps(_mm_permute_ps(v, 0xd2), _mm_permute_ps(q, 0xc9)));
    r = _mm_add_ps(_mm_mul_ps(Splat3(q), c), r);
    return _mm_add_ps(r, r);
}

// Quaternion product conj(a) * b.
static inline __m128 HkQuatInverseMul(__m128 a, __m128 b)
{
    __m128 c = _mm_sub_ps(_mm_mul_ps(_mm_permute_ps(a, 0xd2), _mm_permute_ps(b, 0xc9)),
                          _mm_mul_ps(_mm_permute_ps(a, 0xc9), _mm_permute_ps(b, 0xd2)));
    __m128 v = _mm_add_ps(_mm_mul_ps(b, Splat3(a)), c);
    v = _mm_sub_ps(v, _mm_mul_ps(a, Splat3(b)));
    __m128 w = _mm_dp_ps(a, b, 0xff);
    return _mm_blend_ps(v, w, 8);
}

// (x, y, z) loaded as (x, y, z, y) [V 0x8ea959..0x8ea987].
static inline __m128 LoadVec3(const float* p)
{
    return _mm_setr_ps(p[0], p[1], p[2], p[1]);
}

// ---- functions ----------------------------------------------------------------------------------

// @func 0x008e96d0
// Empty; no callers.  Signature UNRESOLVED.
void sub_08e96d0()
{
}

// @func 0x008e96e0
// Empty; no callers.  Signature UNRESOLVED.
void sub_08e96e0()
{
}

// @func 0x008e96f0
// Empty; no callers.  Signature UNRESOLVED.
void sub_08e96f0()
{
}

// @func 0x008e9700
// Queues pItem on the activated entity list when pEntity is in a world.
void ActivateEntity(Unk_HkRigidBody* pEntity, Unk_HkRigidBody* pItem)
{
    if (HkWorldOf(pEntity)) {
        RECON_ASSERT(g_16b91a8->m_numEntities < ActivatedEntityList::kMaxActivatedBodies,
                     "g_pActivatedEntityList->m_numEntities < ActivatedEntityList::kMaxActivatedBodies",
                     FSE_FILE, "ActivateEntity", 0x75);
        g_16b91a8->m_entities[g_16b91a8->m_numEntities++] = pItem;
    }
}

// @func 0x008e9780
// Empty; called before a change to the body (26 callers).  [I]
void sub_08e9780(RigidBody* pBody)
{
}

// @func 0x008e9790
// Empty; called after a change to the body (26 callers).  [I]
void sub_08e9790(RigidBody* pBody)
{
}

// @func 0x008e97a0
// Motion kind of the body: -1 without a physics body, 0 outside a world, 2 for motion type 4,
// 1 or 2 (field_56 bit 0) for motion type 5, else 3.
I32 sub_08e97a0(const Unk_RigidBodyData* pBody)
{
    if (!pBody->m_pHkBody)
        return -1;
    if (!sub_08e4250() || !HkWorldOf(pBody->m_pHkBody))
        return 0;
    I32 type = HkMotionType(pBody->m_pHkBody);
    if (type == 4)
        return 2;
    if (type == 5)
        return (pBody->field_56 & 1) + 1;
    return 3;
}

// @func 0x008e9800
// Sets the collision layer (filter info bits 0..5); refreshes the world filter when asked.
void sub_08e9800(Unk_HkRigidBody* pEntity, U32 layer, bool update)
{
    HkFilterInfo(pEntity) = (HkFilterInfo(pEntity) & ~0x3fu) | (layer & 0x3f);
    if (update && HkWorldOf(pEntity))
        sub_0f73d00(g_16982c0.m_pWorld, pEntity, 0, 1);
}

// @func 0x008ea290
void HavokSetPositionAndSync(const __m128* pPos, Unk_HkRigidBody* pEntity, Unk_HkRigidBody* pItem)
{
    RECON_ASSERT(IsOk3(pPos), "nextPosition.isOk3()", FSE_FILE, "HavokSetPositionAndSync", 0x1d4);
    ActivateEntity(pEntity, pItem);
    sub_0f6d570(HkMotion(pEntity), pPos);
}

// @func 0x008ea370
void HavokSetPositionRotationAndSync(const __m128* pPos, const __m128* pRot,
                                     Unk_HkRigidBody* pEntity, Unk_HkRigidBody* pItem)
{
    RECON_ASSERT(IsOk3(pPos), "nextPosition.isOk3()", FSE_FILE, "HavokSetPositionRotationAndSync", 0x1e1);
    RECON_ASSERT(sub_0e22920(pRot), "nextOrientation.isOk()", FSE_FILE,
                 "HavokSetPositionRotationAndSync", 0x1e2);
    ActivateEntity(pEntity, pItem);
    sub_0f6d570(HkMotion(pEntity), pPos);
    sub_0f6d580(HkMotion(pEntity), pRot);
}

// @func 0x008ea4b0
void HavokSetTransformAndSync(const Unk_HkTransform* pTrans, Unk_HkRigidBody* pEntity,
                              Unk_HkRigidBody* pItem)
{
    RECON_ASSERT(sub_0e20d30(pTrans), "trans.isOk()", FSE_FILE, "HavokSetTransformAndSync", 0x1f0);
    ActivateEntity(pEntity, pItem);
    sub_0f6d5b0(HkMotion(pEntity), pTrans);
}

// @func 0x008ea590
// Pushes the body locator (moved into the world space pXf) to a keyframed physics body when it
// moved, turned or still has velocity; far moves (squared distance > 400) teleport.
void sub_08ea590(Unk_RigidBodyData* pBody, const Unk_HkQTransform* pXf, Unk_HkRigidBody* pItem,
                 float a, float b)
{
    const RigidBody* pRb = pBody->AsBody();
    __m128 q = pXf->m_rotation;
    __m128 pos = HkRotateInverseDir(q, _mm_sub_ps(pRb->m_loc.m_pos.m, pXf->m_translation));
    __m128 rot = HkQuatInverseMul(q, pRb->m_loc.m_rot.m);

    Unk_HkRigidBody* hk = pBody->m_pHkBody;
    __m128 d = _mm_sub_ps(pos, HkVec(hk, 0x1a0));
    float dist2 = _mm_cvtss_f32(_mm_dp_ps(d, d, 0x7f));
    if (HkMotionType(hk) != 5) {
        __m128 curRot = HkVec(hk, 0x1e0);
        if (g_16982c0.field_601) {
            RigidBody* pWsBody = g_16982c0.m_ws.m_hPrevBody.ToBody();
            if (dist2 > 1e-6f || pWsBody != pRb)
                goto update;
        } else if (dist2 > 1e-6f) {
            goto update;
        }
        float dq = _mm_cvtss_f32(_mm_dp_ps(curRot, rot, 0xff));
        if (0.9999f > __builtin_fabsf(dq))
            goto update;
        hk = pBody->m_pHkBody;
    }
    {
        __m128 v0 = HkVec(hk, 0x230);
        __m128 v1 = HkVec(hk, 0x240);
        if (_mm_cvtss_f32(_mm_dp_ps(v0, v0, 0x7f)) > 1e-4f ||
            _mm_cvtss_f32(_mm_dp_ps(v1, v1, 0x7f)) > 1e-4f ||
            pBody->field_ac_b26)
            goto update;
    }
    return;

update:
    if (dist2 > 400.0f)
        HavokSetPositionRotationAndSync(&pos, &rot, pBody->m_pHkBody, pItem);
    else
        sub_08e9de0(&pos, &rot, pBody->m_pHkBody, pItem, a, b);
}

// @func 0x008ea790
// Pushes the body locator, moved into the world space pXf, to the physics body.
void sub_08ea790(Unk_RigidBodyData* pBody, const Unk_HkQTransform* pXf, Unk_HkRigidBody* pItem)
{
    const RigidBody* pRb = pBody->AsBody();
    __m128 q = pXf->m_rotation;
    __m128 pos = HkRotateInverseDir(q, _mm_sub_ps(pRb->m_loc.m_pos.m, pXf->m_translation));
    __m128 rot = HkQuatInverseMul(q, pRb->m_loc.m_rot.m);
    HavokSetPositionRotationAndSync(&pos, &rot, pBody->m_pHkBody, pItem);
    // Activated a second time (as compiled).
    ActivateEntity(pBody->m_pHkBody, pItem);
}

// @func 0x008ea8f0
// Pushes the body velocities (field_bc linear, field_b0 angular), relative to the moving world
// space, to the physics body unless it is keyframed (motion type 5); clears field_c8..field_d4.
void sub_08ea8f0(Unk_RigidBodyData* pBody, const Unk_HavokWorldSpace* pWs, Unk_HkRigidBody* pItem)
{
    Unk_HkRigidBody* hk = pBody->m_pHkBody;
    if (HkMotionType(hk) == 5)
        return;

    __m128 lin = LoadVec3(pBody->field_bc);
    __m128 ang = LoadVec3(pBody->field_b0);
    pBody->field_c8[0] = 0.0f;
    pBody->field_c8[1] = 0.0f;
    pBody->field_c8[2] = 0.0f;
    pBody->field_d4[0] = 0.0f;
    pBody->field_d4[1] = 0.0f;
    pBody->field_d4[2] = 0.0f;

    __m128 r = _mm_sub_ps(pBody->AsBody()->m_loc.m_pos.m, pWs->m_qTrans.m_translation);
    __m128 w = pWs->field_70;
    __m128 c = _mm_sub_ps(_mm_mul_ps(_mm_permute_ps(w, 0xc9), _mm_permute_ps(r, 0xd2)),
                          _mm_mul_ps(_mm_permute_ps(w, 0xd2), _mm_permute_ps(r, 0xc9)));
    // UNRESOLVED: 0xe24cf0 reads a quaternion (rsi) and a vector (rdx) and writes a vector (rdi);
    // unk/ndphys.h declares it as an Unk_HkQTransform member, so it is called through casts.
    Unk_HkQTransform linV;
    linV.m_rotation = _mm_sub_ps(_mm_sub_ps(lin, c), pWs->field_60);
    linV.sub_0e24cf0(pWs->m_qTrans, linV);
    Unk_HkQTransform angV;
    angV.m_rotation = _mm_sub_ps(ang, pWs->field_70);
    angV.sub_0e24cf0(pWs->m_qTrans, angV);
    sub_0f6d5d0(HkMotion(hk), &linV.m_rotation);
    sub_0f6d5e0(HkMotion(hk), &angV.m_rotation);
    ActivateEntity(pBody->m_pHkBody, pItem);
}

// @func 0x008eaab0
// Same code as 0x8ea790.
void sub_08eaab0(Unk_RigidBodyData* pBody, const Unk_HkQTransform* pXf, Unk_HkRigidBody* pItem)
{
    const RigidBody* pRb = pBody->AsBody();
    __m128 q = pXf->m_rotation;
    __m128 pos = HkRotateInverseDir(q, _mm_sub_ps(pRb->m_loc.m_pos.m, pXf->m_translation));
    __m128 rot = HkQuatInverseMul(q, pRb->m_loc.m_rot.m);
    HavokSetPositionRotationAndSync(&pos, &rot, pBody->m_pHkBody, pItem);
    ActivateEntity(pBody->m_pHkBody, pItem);
}

// @func 0x008eac10
// Applies the pending changes of a body to its physics body (called per body after the step,
// 0x90f86e).  pChanged is queued on the motion change list when the motion kind changed.
void FrameSyncEnd(Unk_RigidBodyData* pBody, const Unk_HavokWorldSpace* pWs, RigidBody* pChanged,
                  Unk_HkRigidBody* pItem, float a, float b)
{
    // Owner process access hooks; the process itself is not used.
    Unk_ProcessFromHandle(pBody->field_88, pBody->field_90);

    I32 kind = sub_08e97a0(pBody);
    U32 lastKind = pBody->field_ac_16;
    if (kind != (I32)lastKind) {
        RECON_ASSERT(g_16b91b0->m_numBodies < MotionChangeList::kMaxChangedMotionBodies,
                     "g_pMotionChangeList->m_numBodies < MotionChangeList::kMaxChangedMotionBodies",
                     FSE_FILE, "FrameSyncEnd", 0x2b5);
        g_16b91b0->m_bodies[g_16b91b0->m_numBodies++] = pChanged;
    }

    if (kind == 2 && !(pBody->field_56 & 1) && !pBody->field_ac_b1)
        sub_08ea590(pBody, &pWs->m_qTrans, pItem, a, b);

    if (kind != 0 && pBody->field_ac_b1) {
        const RigidBody* pRb = pBody->AsBody();
        __m128 q = pWs->m_qTrans.m_rotation;
        __m128 pos = HkRotateInverseDir(q, _mm_sub_ps(pRb->m_loc.m_pos.m, pWs->m_qTrans.m_translation));
        __m128 rot = HkQuatInverseMul(q, pRb->m_loc.m_rot.m);
        HavokSetPositionRotationAndSync(&pos, &rot, pBody->m_pHkBody, pItem);
        ActivateEntity(pBody->m_pHkBody, pItem);
    }

    if (pBody->field_ac_b2 || (kind == 0 && lastKind == 3))
        sub_08ea8f0(pBody, pWs, pItem);

    if (pBody->field_ac_b4) {
        sub_08e9800(pBody->m_pHkBody, pBody->m_layer, true);
        pBody->field_ac_b4 = 0;
    }

    if (pBody->field_ac_b3) {
        HkWord(pBody->m_pHkBody, 0x214) = pBody->field_a6;
        HkWord(pBody->m_pHkBody, 0x216) = pBody->field_aa;
        pBody->field_ac_b3 = 0;
    }

    if (kind == 3 && pBody->field_ac_b5) {
        I32 v = pBody->field_ac_18;
        if (HkByte4a(pBody->m_pHkBody) != v)
            HkByte4a(pBody->m_pHkBody) = (U8)v;
        pBody->field_ac_b5 = 0;
    }

    pBody->field_ac_b1 = 0;
    pBody->field_ac_b2 = 0;
}

// Partial views local to the target motion routines. Offsets relative to the
// entity's motion object (+0x150). The transform starts another 0x20 bytes in.
struct Unk_925Sweep {
    __m128 axes[3], origin;
    __m128 oldCenter, center;
    __m128 oldRotation, rotation;
    __m128 localCenter, deltaAngle;
    U8 pad_a0[10];
    U8 maxLinear, maxAngular;
};
static_assert(offsetof(Unk_925Sweep, maxLinear) == 0xaa, "linear limit");

static inline __m128 Cross925(__m128 a, __m128 b)
{
    return _mm_sub_ps(_mm_mul_ps(_mm_permute_ps(a, 0xc9), _mm_permute_ps(b, 0xd2)),
                      _mm_mul_ps(_mm_permute_ps(a, 0xd2), _mm_permute_ps(b, 0xc9)));
}

// One Newton step. The multiply grouping differs from UnkV_RsqrtNR.
static inline __m128 InvLen925(__m128 n)
{
    const __m128 r = _mm_rsqrt_ps(n);
    const __m128 correction = _mm_sub_ps(_mm_set1_ps(3), _mm_mul_ps(r, _mm_mul_ps(n, r)));
    return _mm_mul_ps(_mm_mul_ps(r, _mm_set1_ps(0.5f)), correction);
}

static inline __m128 Unit925(__m128 v)
{
    return _mm_mul_ps(v, InvLen925(_mm_dp_ps(v, v, 0xff)));
}

static inline void UpdateOrigin925(Unk_925Sweep* s)
{
    sub_0e20300(s->axes, &s->rotation);
    const __m128 p = s->localCenter;
    const __m128 xy = _mm_add_ps(_mm_mul_ps(_mm_permute_ps(p, 0), s->axes[0]),
                                  _mm_mul_ps(_mm_permute_ps(p, 0x55), s->axes[1]));
    s->origin = _mm_sub_ps(s->center, _mm_add_ps(_mm_mul_ps(_mm_permute_ps(p, 0xaa), s->axes[2]), xy));
}

static inline float Limit925(U8 index)
{
    if (!index) return 0;
    const U32 bits = (U32(g_113f750[index]) << 12) + 0x3b800000;
    return _mm_cvtss_f32(_mm_castsi128_ps(_mm_cvtsi32_si128(bits)));
}

// @func 0x008e9840
void sub_08e9840(const float* step, __m128* linear, __m128* angular, Unk_925Sweep* s)
{
    const __m128 limit = _mm_set1_ps(1000000.0f);
    const __m128 sign = _mm_set1_ps(-0.0f);
    const __m128 ok = _mm_and_ps(_mm_cmplt_ps(_mm_andnot_ps(sign, *linear), limit),
                                  _mm_cmplt_ps(_mm_andnot_ps(sign, *angular), limit));
    if ((_mm_movemask_ps(ok) & 7) != 7)
        *linear = *angular = g_1c06690[0x1a];

    s->oldCenter = _mm_blend_ps(s->center, _mm_set1_ps(step[0]), 8);
    const float speed2 = _mm_cvtss_f32(_mm_dp_ps(*linear, *linear, 0x7f));
    const float maxSpeed = Limit925(s->maxLinear);
    if (speed2 > maxSpeed * maxSpeed)
        *linear = _mm_mul_ps(*linear, _mm_set1_ps(maxSpeed * (1.0f / __builtin_sqrtf(speed2))));
    s->center = _mm_add_ps(s->center, _mm_mul_ps(*linear, _mm_set1_ps(step[2])));
    s->center = _mm_blend_ps(s->center, _mm_set1_ps(step[3]), 8);
    s->oldRotation = s->rotation;

    __m128 dq = _mm_mul_ps(*angular, _mm_set1_ps(step[2] * 0.5f));
    float t = _mm_cvtss_f32(_mm_dp_ps(dq, dq, 0x7f)) * 0.405284703f;
    const float maxAngle = _mm_cvtss_f32(_mm_min_ss(_mm_set_ss(0.9f),
        _mm_set_ss(step[2] * Limit925(s->maxAngular))));
    if (!(maxAngle * maxAngle >= t)) {
        const __m128 scale = _mm_set1_ps(maxAngle * (1.0f / __builtin_sqrtf(t)));
        *angular = _mm_mul_ps(*angular, scale);
        dq = _mm_mul_ps(dq, scale);
        t = maxAngle * maxAngle;
    }
    const float t2 = t * t;
    const float w = ((-0.822948f * t + 1.0f) + t2 * -0.130529f) + (-0.044408f * t) * t2;
    dq = _mm_blend_ps(dq, _mm_set1_ps(w), 8);
    const __m128 q = s->rotation;
    const __m128 v = _mm_add_ps(_mm_mul_ps(Splat3(q), dq),
                                 _mm_add_ps(_mm_mul_ps(q, Splat3(dq)), Cross925(dq, q)));
    const __m128 scalar = _mm_sub_ps(Splat3(_mm_mul_ps(q, dq)), _mm_dp_ps(dq, q, 0x7f));
    s->deltaAngle = _mm_blend_ps(_mm_add_ps(dq, dq), _mm_set1_ps(__builtin_sqrtf(t) * 3.14159274f), 8);
    s->rotation = Unit925(_mm_blend_ps(v, scalar, 8));
    UpdateOrigin925(s);
}

static inline void Target925(const __m128* pos, const __m128* rot, Unk_HkRigidBody* body,
                             float time, float invDt)
{
    auto* s = (Unk_925Sweep*)((U8*)body + 0x170);
    const __m128 prev = s->center;
    __m128 offset;
    sub_0e24c70(&offset, rot, &s->localCenter);
    const __m128 end = _mm_add_ps(offset, *pos);
    const __m128 linear = _mm_mul_ps(_mm_set1_ps(invDt), _mm_sub_ps(end, prev));
    sub_0f6d5d0(HkMotion(body), &linear);
    s->oldCenter = _mm_blend_ps(prev, _mm_set1_ps(time), 8);
    s->center = _mm_blend_ps(end, _mm_set1_ps(invDt), 8);

    const __m128 q = s->rotation, goal = *rot;
    const __m128 xyz = _mm_add_ps(_mm_mul_ps(goal, Splat3(q)),
        _mm_sub_ps(Cross925(q, goal), _mm_mul_ps(q, Splat3(goal))));
    const __m128 delta = Unit925(_mm_blend_ps(xyz, _mm_dp_ps(goal, q, 0xff), 8));
    const __m128 w = Splat3(delta);
    const float absW = __builtin_fabsf(_mm_cvtss_f32(w));
    const float half = absW >= 1.0f ? 0.0f : acosf(absW);
    const float angle = half + half;
    const __m128 len2 = _mm_dp_ps(delta, delta, 0x7f);
    __m128 axisAngle = _mm_setzero_ps(), angular = _mm_setzero_ps();
    if (_mm_cvtss_f32(len2) > _mm_cvtss_f32(g_1c06690[0x20])) {
        const __m128 zero = _mm_setzero_ps();
        const __m128 factor = _mm_andnot_ps(_mm_cmple_ps(len2, zero), InvLen925(len2));
        const __m128 sign = _mm_and_ps(_mm_cmplt_ps(w, zero), _mm_set1_ps(-0.0f));
        const __m128 axis = _mm_xor_ps(sign, _mm_mul_ps(delta, factor));
        axisAngle = _mm_mul_ps(_mm_set1_ps(angle), axis);
        angular = _mm_mul_ps(axisAngle, _mm_set1_ps(invDt));
    }
    sub_0f6d5e0(HkMotion(body), &angular);
    s->oldRotation = q;
    s->rotation = *rot;
    s->deltaAngle = _mm_blend_ps(axisAngle, _mm_set1_ps(angle), 8);
}

// @func 0x008e9b70
void sub_08e9b70(const __m128* pos, const __m128* rot, Unk_HkRigidBody* body, float time, float invDt)
{
    Target925(pos, rot, body, time, invDt);
}

// @func 0x008e9de0
void sub_08e9de0(const __m128* pos, const __m128* rot, Unk_HkRigidBody* body,
                 Unk_HkRigidBody* item, float time, float dt)
{
    // Round at the current clock magnitude before computing the reciprocal.
    const float elapsed = (time + dt) - time;
    const float invDt = elapsed == 0 ? 0 : 1.0f / elapsed;
    ActivateEntity(body, item);
    auto* s = (Unk_925Sweep*)((U8*)body + 0x170);
    const float t = (time - _mm_cvtss_f32(Splat3(s->oldCenter))) * _mm_cvtss_f32(Splat3(s->center));
    const __m128 f = _mm_set1_ps(_mm_cvtss_f32(_mm_min_ss(
        _mm_max_ss(_mm_set_ss(t), _mm_setzero_ps()), _mm_set_ss(1.0f))));
    const __m128 center = _mm_add_ps(s->oldCenter, _mm_mul_ps(_mm_sub_ps(s->center, s->oldCenter), f));
    const __m128 sum = _mm_add_ps(s->oldRotation, s->rotation);
    const __m128 n = _mm_dp_ps(sum, sum, 0xff);
    const __m128 half = g_1c06690[0x10];
    const __m128 guess = _mm_sub_ps(_mm_set1_ps(0.75f), _mm_mul_ps(n, _mm_set1_ps(0.125f)));
    const __m128 scaled = _mm_mul_ps(guess, _mm_mul_ps(_mm_mul_ps(n, half), guess));
    const __m128 mid = _mm_mul_ps(sum, _mm_mul_ps(guess, _mm_sub_ps(_mm_set1_ps(1.5f), scaled)));
    const __m128 u = _mm_mul_ps(f, g_1c06690[3]);
    __m128 q;
    if (_mm_cvtss_f32(f) < _mm_cvtss_f32(half))
        q = _mm_add_ps(s->oldRotation, _mm_mul_ps(u, _mm_sub_ps(mid, s->oldRotation)));
    else
        q = _mm_add_ps(mid, _mm_mul_ps(_mm_sub_ps(s->rotation, mid), _mm_sub_ps(u, g_1c06690[2])));
    s->oldRotation = s->rotation = Unit925(q);
    s->oldCenter = _mm_blend_ps(center, _mm_set1_ps(time), 8);
    s->center = _mm_blend_ps(center, g_1c06690[1], 8);
    UpdateOrigin925(s);
    Target925(pos, rot, body, time, invDt);
}
