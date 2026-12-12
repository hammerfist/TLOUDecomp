// shared/src/gamelib/ndphys/jointed-body-penetration.cpp (TU 1004, 0x97b170..0x97c1e0, 7 functions).
// Reconstruction by o55-gphys-2.  Path from the assert file string.
//
// Penetration test of a ragdoll (jointed body): each bone segment (parent joint to joint) is
// probed in both directions with a cast job; per probe the state, hit and body hit are kept in
// three arrays of 2 * m_numBones entries.
//
// Names with image evidence: Reload, TakeOver (assert function names), m_ragdollSkeleton,
// m_numBones (assert expressions).  The class name is UNRESOLVED (Unk_JointedBodyPenetration).
//
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/bound-frame.h"   // Locator, UnkQ_Rotate, UnkQ_Mul
#include "unk/ndphys.h"
#include "unk/game-object.h"

typedef uint32_t U32;
typedef int32_t  I32;

#define JBP_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/ndphys/jointed-body-penetration.cpp"

// @func 0x0097b170
// Init [I]: takes the skeleton, allocates the three per-probe arrays (two probes per bone),
// clears the first m_numBones states and marks the body as penetrating until the first test.
void Unk_JointedBodyPenetration::sub_097b170(const Unk_HkaSkeleton* pSkel, void* p100)
{
    m_ragdollSkeleton = pSkel;
    I32 numBones = pSkel->m_numBonesArr;
    m_numBones = numBones;
    field_10 = new I32[2 * numBones];
    field_18 = new Unk_PenetrationHit[2 * numBones];
    field_20 = new Unk_HkRigidBody*[2 * numBones];
    for (I32 i = 0; i < numBones; i++)
        field_10[i] = 0;
    field_28 = true;
    field_100 = p100;
}

// @func 0x0097b240
// Clear [I]: clears the first m_numBones probe states and the penetration flag.
void Unk_JointedBodyPenetration::sub_097b240()
{
    for (I32 i = 0; i < m_numBones; i++)
        field_10[i] = 0;
    field_28 = false;
}

// @func 0x0097b280
// Name: Reload [string-evidence: assert function name].  Takes a new skeleton with the same
// number of bones, then clears (sub_097b240, inlined).
void Unk_JointedBodyPenetration::Reload(const Unk_HkaSkeleton* pSkel)
{
    m_ragdollSkeleton = pSkel;
    RECON_ASSERT(pSkel->m_numBonesArr == m_numBones, "m_ragdollSkeleton->m_bones.getSize() == m_numBones",
                 JBP_FILE, "Reload", 0x2b);
    sub_097b240();
}

// @func 0x0097b300
// Name: TakeOver [string-evidence: assert function name].  Copies the probe arrays and the flag
// of another instance on the same skeleton.
void Unk_JointedBodyPenetration::TakeOver(const Unk_JointedBodyPenetration* pOther)
{
    RECON_ASSERT(m_numBones == pOther->m_numBones, "m_numBones == pOther->m_numBones", JBP_FILE, "TakeOver", 0x31);
    RECON_ASSERT(m_ragdollSkeleton == pOther->m_ragdollSkeleton, "m_ragdollSkeleton == pOther->m_ragdollSkeleton",
                 JBP_FILE, "TakeOver", 0x32);
    memcpy(field_10, pOther->field_10, m_numBones * 2 * sizeof(I32));
    memcpy(field_18, pOther->field_18, m_numBones * 2 * sizeof(Unk_PenetrationHit));
    memcpy(field_20, pOther->field_20, m_numBones * 2 * sizeof(Unk_HkRigidBody*));
    field_28 = pOther->field_28;
}

// @func 0x0097b3d0
// Kick the bone probes [I] (called from PostHavokStep).  Unless a penetration is pending and
// g_1520ac5 is clear: the root locator is brought into the physics world space, each bone
// segment of the model-space pose is placed with it and probed parent -> joint (probe i - 1)
// and joint -> parent (probe i - 1 + m_numBones - 1), ignoring pOwner, on layers 0x178a1a.
void Unk_JointedBodyPenetration::sub_097b3d0(const Unk_HkQsTransform* pPoseMs, const Locator& loc,
                                             const Unk_PenetrationOwner* pOwner)
{
    const Unk_HkQTransform& ws = g_16982c0.m_ws.m_qTrans;
    __m128 pos = _mm_add_ps(UnkQ_Rotate(ws.m_rotation, loc.m_pos.m), ws.m_translation);
    if (field_28 && !g_1520ac5)
        return;

    Unk_CastJob* pJob = (Unk_CastJob*)m_castJob;
    U32 numBones = m_numBones;
    sub_0935c70(pJob, 2 * numBones - 2, 1, 0x20, 5, 0, 0);
    if ((U32)m_numBones >= 2) {
        __m128 rot = UnkQ_Mul(ws.m_rotation, loc.m_rot.m);
        for (U32 i = 1; i < (U32)m_numBones; i++) {
            I32 parent = m_ragdollSkeleton->m_parentIndices[i];
            Unk_Vec4 from = _mm_add_ps(pos, UnkQ_Rotate(rot, pPoseMs[parent].m_translation));
            Unk_Vec4 to = _mm_add_ps(pos, UnkQ_Rotate(rot, pPoseMs[i].m_translation));
            sub_0935fd0(pJob, i - 1, &from, &to);
            sub_0935fd0(pJob, numBones - 1 + i - 1, &to, &from);
        }
    }

    Unk_CastIgnoreHandle ignore;
    if (pOwner) {
        ignore.field_00 = pOwner->field_78;
        ignore.field_08 = pOwner->field_8c;
    } else {
        ignore.field_00 = 0;
        ignore.field_08 = 0;
    }
    sub_0936160(pJob, 0x178a1a, 0, &ignore);
    sub_0935e50(pJob, "", 0, "", 0);
}

static inline bool IgnoreBody(const void* list, const Unk_HkRigidBody* body)
{
    const Unk_HkRigidBody* const* ignored = static_cast<const Unk_HkRigidBody* const*>(list);
    for (U32 i = 0; i < 32; ++i)
        if (ignored[i] == body)
            return true;
    return false;
}
static inline void ProbeEndpoints(Unk_CastJob* job, U32 probe)
{
    if (g_16e4370) {
        sub_09366b0(job, probe);
        sub_09366d0(job, probe);
    }
}

// @func 0x0097b720
bool Unk_JointedBodyPenetration::sub_097b720()
{
    for (I32 i = 0; i < 2 * m_numBones; ++i)
        field_10[i] = 0;
    Unk_CastJob* job = reinterpret_cast<Unk_CastJob*>(m_castJob);
    if (!sub_0935fa0(job))
        return false;
    sub_0927f80(job);
    U32 hits = 0;
    U32 count = m_numBones;
    for (U32 i = 1; i < (U32)m_numBones; ++i) {
        U32 forward = i - 1, reverse = count + i - 2;
        bool a = sub_0936800(job, forward, 0);
        bool b = sub_0936800(job, reverse, 0);
        if (a && IgnoreBody(field_100, sub_0936b60(job, forward, 0)))
            a = false;
        if (b && IgnoreBody(field_100, sub_0936b60(job, reverse, 0)))
            b = false;

        if (a) {
            field_18[i].field_00 = sub_0936a50(job, forward, 0).m;
            field_18[i].field_10 = sub_0936ab0(job, forward, 0).m;
            field_20[i] = sub_0936b60(job, forward, 0);
            field_10[i] = 1;
            ++hits;
            ProbeEndpoints(job, forward);
        }
        if (b) {
            U32 j = m_numBones + i;
            field_18[j].field_00 = sub_0936a50(job, reverse, 0).m;
            field_18[j].field_10 = _mm_sub_ps(_mm_setzero_ps(), sub_0936ab0(job, reverse, 0).m);
            field_20[m_numBones + i] = sub_0936b60(job, reverse, 0);
            field_10[m_numBones + i] = 1;
            ++hits;
            ProbeEndpoints(job, reverse);
        }
        if (!a && !b)
            ProbeEndpoints(job, forward);
    }
    sub_0935fc0(job);
    field_28 = !hits;
    if (!hits)
        return false;
    for (int16_t i = 1; i < m_numBones; ++i) {
        I32 parent = m_ragdollSkeleton->m_parentIndices[i];
        if (parent < 0)
            continue;
        if (field_10[parent])
            field_10[i] = 2;
        if (field_10[m_numBones + parent] && field_10[m_numBones + i] != 1)
            field_10[m_numBones + i] = 2;
    }
    return true;
}

static inline __m128 Cross1004(__m128 a, __m128 b)
{
    return _mm_permute_ps(a, 0xc9) * _mm_permute_ps(b, 0xd2)
         - _mm_permute_ps(a, 0xd2) * _mm_permute_ps(b, 0xc9);
}
static inline __m128 VelocityAt(const Unk_HkRigidBody* body, __m128 point)
{
    const __m128* velocity = reinterpret_cast<const __m128*>(reinterpret_cast<const uint8_t*>(body) + 0x230);
    return velocity[0] + Cross1004(velocity[1], point - body->field_1c0);
}

// @func 0x0097bf20
void Unk_JointedBodyPenetration::ApplyImpulse(I32 bone, Unk_HkRigidBody* body, bool inverse)
{
    RECON_ASSERT(!inverse, "!inverse", JBP_FILE, "ApplyImpulse", 0xf0);
    I32 base = inverse ? m_numBones : 0;
    while (field_10[bone + base] != 1) {
        bone = m_ragdollSkeleton->m_parentIndices[bone];
        if (bone < 0)
            return;
    }
    I32 index = bone + base;
    const auto& ws = g_16982c0.m_ws.m_qTrans;
    __m128 normal = field_18[index].field_10;
    __m128 point = field_18[index].field_00;
    sub_0e24cf0(&normal, &ws.m_rotation, &normal);

    __m128 q = ws.m_rotation;
    __m128 v = point - ws.m_translation;
    __m128 result = q * _mm_dp_ps(q, v, 0x7f) + v * (UnkV_Splat3(q * q) - g_1c06690[16])
                  + UnkV_Splat3(q) * Cross1004(v, q);
    point = result + result;
    __m128 relative = VelocityAt(body, point) - VelocityAt(field_20[index], point);
    __m128 speed = _mm_min_ps(_mm_setzero_ps(), _mm_dp_ps(relative, normal, 0x7f));
    void* motion = reinterpret_cast<uint8_t*>(body) + 0x150;
    __m128 impulse = _mm_set1_ps(sub_0f6d530(motion)) * (_mm_set1_ps(g_1520ac8) - speed) * normal;
    if (inverse)
        impulse = -impulse;
    sub_0f69180(body);
    typedef void (*ApplyFn)(void*, const __m128*);
    (*reinterpret_cast<ApplyFn**>(motion))[0xa8 / 8](motion, &impulse);
    if (g_16e4370) {
        __m128 pos = body->field_1a0;
        sub_08e22c0(&pos);
        // Inline the one-vector wrapper at 0x8e23e0.
        sub_0e24c70(&impulse, &ws.m_rotation, &impulse);
        sub_0f6d530(motion);
    }
}
