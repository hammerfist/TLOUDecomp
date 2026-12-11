// TU 583 (no source path; 0x5c6da0..0x5c76d9, 5 functions).  Reconstruction by o55-gunk-3.
//
// Why the path is unknown: no __FILE__ or other path string in the TU.  It sits between
// t1ps4/src/game/player/melee/npc-melee-control.cpp (TU 582) and the path-less TU 584, inside the
// player/melee directory run (TUs 575..596) [I].
//
// Contents: Unk_5c6da0 (unk/game-player.h), the object at +0x20 of the melee control base
// Unk_14c4430 (TU 577).  It owns a sphere cast job at +0x10 with four probes, opened by 0x5c73f0
// from a locator: two start points 1.4 and 1.0 above the position, each probed forwards and
// backwards along half the locator's local z axis (radius 0.2).  0x5c6dd0 reads the result of one
// probe (probes 1 and 3 only when 0 and 2 found nothing), turns it into a locator on the hit and
// carries it along with the hit body's motion.  Roles [I].
#include <math.h>
#include <stddef.h>
#include <stdint.h>

#include "unk/bound-frame.h"   // Locator, RigidBody, UnkQ_*
#include "unk/game-object.h"   // sub_0927c10, sub_0927f80
#include "unk/game-player.h"   // Unk_5c6da0, sub_05ec6e0
#include "unk/ndphys.h"        // sphere job entries (TU 958), Unk_ProbeHitObject, Unk_ProbeFilter28
#include "unk/process.h"       // Process, Unk_ProcessFromHandle
#include "unk/simd-vec.h"

// Local z axis of a rotation quaternion: 2 (xz + wy, yz - wx, -(xx + yy), yz - wx) + (0, 0, 1, 0).
// Same sequence as tu_0177.cpp's.  [V 0x5c7496..0x5c74fa]
static inline __m128 Unk_QuatAxisZ(__m128 q)
{
    const __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    const __m128 qq = _mm_mul_ps(q, q);
    const __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    const __m128 c = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    const __m128 b = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(qq), UnkV_Splat1(qq)));
    __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(a, b), c);
    v = _mm_add_ps(v, v);
    return _mm_add_ps(v, _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
}

// @func 0x005c6da0 sym=_ZN10Unk_5c6da0D2Ev
// Close the job, then its destructor (sub_0927c10; the member's destructor written out).
Unk_5c6da0::~Unk_5c6da0()
{
    sub_0937230(Job());
    sub_0927c10(Job());
}

// @func 0x005c6dd0
// Result of probe i.  Probe 1 (3) is used only when probe 0 (2) has no usable hit.  A hit counts
// when its normal is not too steep (-normal.y <= 0.7), surface bit 0x1000 is clear and
// sub_05ec6e0 accepts the hit process.  *pLoc gets the hit position (hit point + sub_0937c30) and
// a yaw rotation (sub_0c6e0b0) facing the probe direction; when the hit has a body, the locator
// is moved from the body's sub_090b170 locator to its sub_090b000 locator.  *ppHit gets the hit
// process.
bool Unk_5c6da0::sub_05c6dd0(int32_t i, Locator* pLoc, Process** ppHit)
{
    Process* pOther = NULL;
    if (i == 1) {
        if (sub_05c6dd0(0, pLoc, &pOther))
            return false;
    } else if (i == 3) {
        if (sub_05c6dd0(2, pLoc, &pOther))
            return false;
    }

    Unk_CastJob* pJob = Job();
    if (!sub_0937210(pJob))
        return false;
    sub_0927f80(pJob);
    if (sub_09377f0(pJob, i) == 0)
        return false;

    Unk_Vec4 normal = _mm_sub_ps(_mm_setzero_ps(), sub_0937ab0(pJob, i, 0).m);
    if (_mm_cvtss_f32(_mm_movehdup_ps(normal.m)) > 0.7f)
        return false;
    if (sub_0937ba0(pJob, i, 0) & 0x1000)
        return false;
    Unk_ProbeHitObject hit = sub_0937b40(pJob, i, 0);
    if (!sub_05ec6e0(Unk_ProcessFromHandle((Unk_ProcessHandleRec*)hit.m_rec, hit.m_pid)))
        return false;

    Unk_Vec4 point = sub_0937a60(pJob, i, 0);
    Unk_Vec4 offset = sub_0937c30(pJob, i, 0);
    Unk_Vec4 pos = _mm_add_ps(point.m, offset.m);
    Unk_Vec4 dir = sub_0937730(pJob, i);

    float cosA = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(normal.m, dir.m)));
    cosA = cosA > -1.0f ? cosA : -1.0f;
    cosA = cosA < 1.0f ? cosA : 1.0f;
    float angle = acosf(cosA);
    float degrees = angle * 57.29578f;
    if (degrees > 0.0f) {
        // Slerp from the normal towards the probe direction by t = 0 / degrees.
        // UNRESOLVED: the numerator is the constant 0 in the image (a zero limit angle?), so the
        // result is the normal for any finite angle.
        float t = 0.0f / degrees;
        float s = sinf(angle);
        __m128 b = _mm_mul_ps(_mm_set1_ps(sinf(angle * t) / s), dir.m);
        __m128 v = _mm_add_ps(_mm_mul_ps(normal.m, _mm_set1_ps(sinf((1.0f - t) * angle) / s)), b);
        dir = UnkV_NormalizeOr(v, UnkV_Dot3(v, v), normal.m);
    }

    pLoc->m_pos = pos;
    pLoc->m_rot = sub_0c6e0b0(dir);

    Unk_ProbeHitObject hitBody = sub_0937b40(pJob, i, 0);
    // The handle's first word is passed to rigid-body.cpp as the body itself (no ToBody).
    if (const RigidBody* pBody = hitBody.m_hBody.m_pBody) {
        Locator from = sub_090b170(pBody);
        __m128 localPos = UnkQ_InvRotate(from.m_rot.m, _mm_sub_ps(pLoc->m_pos.m, from.m_pos.m));
        __m128 localRot = UnkQ_Mul(UnkQ_Conj(from.m_rot.m), pLoc->m_rot.m);
        Locator to = sub_090b000(pBody);
        pLoc->m_pos = _mm_add_ps(UnkQ_Rotate(to.m_rot.m, localPos), to.m_pos.m);
        pLoc->m_rot = UnkQ_Mul(to.m_rot.m, localRot);
    }

    Unk_ProbeHitObject hitProc = sub_0937b40(pJob, i, 0);
    *ppHit = Unk_ProcessFromHandle((Unk_ProcessHandleRec*)hitProc.m_rec, hitProc.m_pid);
    return true;
}

// @func 0x005c73f0
// Reopen the job with 4 probes and kick it: from 1.4 and 1.0 above loc's position, forwards
// (probes 0, 1) and backwards (probes 2, 3) along half of loc's local z axis; layers 0x10001a,
// radius 0.2.  The half axis is kept in m_dir.
void Unk_5c6da0::sub_05c73f0(Locator loc)
{
    Unk_CastJob* pJob = Job();
    if (sub_0937210(pJob))
        sub_0937230(pJob);
    sub_0936fc0(pJob, 4, 1, 0, 7, NULL, 0);

    Unk_Vec4 end;
    Unk_Vec4 high = _mm_add_ps(loc.m_pos.m, _mm_setr_ps(0.0f, 1.4f, 0.0f, 1.4f));
    Unk_Vec4 low = _mm_add_ps(loc.m_pos.m, _mm_setr_ps(0.0f, 1.0f, 0.0f, 1.0f));
    Unk_ProbeFilter28 filter;
    filter.m_layers = 0x10001a;
    filter.field_08 = 0;
    filter.field_10 = NULL;
    filter.field_18 = 0;
    filter.field_20 = 0;
    __m128 fwd = _mm_mul_ps(Unk_QuatAxisZ(loc.m_rot.m), _mm_set1_ps(0.5f));

    end = _mm_add_ps(high.m, fwd);
    sub_0937240(pJob, 0, &high, &end);
    sub_09375a0(pJob, 0, &filter);
    sub_09372b0(pJob, 0, 0.2f);

    end = _mm_add_ps(low.m, fwd);
    sub_0937240(pJob, 1, &low, &end);
    sub_09375a0(pJob, 1, &filter);
    sub_09372b0(pJob, 1, 0.2f);

    __m128 back = _mm_sub_ps(_mm_setzero_ps(), fwd);
    end = _mm_add_ps(back, high.m);
    sub_0937240(pJob, 2, &high, &end);
    sub_09375a0(pJob, 2, &filter);
    sub_09372b0(pJob, 2, 0.2f);

    end = _mm_add_ps(back, low.m);
    sub_0937240(pJob, 3, &low, &end);
    sub_09375a0(pJob, 3, &filter);
    sub_09372b0(pJob, 3, 0.2f);

    m_dir = fwd;
    sub_09370e0(pJob, "", 0, "", 0);
}

// @func 0x005c7670
// Probe i from *pStart to *pStart + *pDelta with filter pFilter, radius 0.2.  No callers in the
// image (role UNRESOLVED).
void Unk_5c6da0::sub_05c7670(int32_t i, const Unk_Vec4* pStart, const Unk_Vec4* pDelta, const void* pFilter)
{
    Unk_Vec4 end = _mm_add_ps(pStart->m, pDelta->m);
    sub_0937240(Job(), i, pStart, &end);
    sub_09375a0(Job(), i, pFilter);
    sub_09372b0(Job(), i, 0.2f);
}

// @func 0x005c76d0
// Close the job.
void Unk_5c6da0::sub_05c76d0()
{
    sub_0937230(Job());
}
