// t1ps4/src/game/interactable/push-object-taps.cpp (TU 361, 0x2d3aa0..0x2d7912, 19 functions).
// Reconstruction by o55-gint-1.  Path from the assert strings ('IsFinite(probes.m_probeContactPt[ii])'
// in GatherMagnetProbes).
//
// PushObject (type record, vtable 0x14a3ab0, parent NdSimpleObject; unk/game-interactable.h):
// traversal action packs ("taps") carried by a push object's spawner, its platform control
// (NdGameObject +0x278, platform-control.cpp), the bodies' horizontal motion and yaw rotation,
// and the magnet probes.  The class layout belongs to push-object.cpp (TU 363).
//
// Not reconstructed (left out, see the report): 0x2d3f40 (2727 bytes), 0x2d49f0 (5771 bytes),
// 0x2d6690 (1218 bytes), 0x2d7090 (2178 bytes; inlines GatherMagnetProbes twice).
//
// Names: PushObject (type record), GatherMagnetProbes (__FUNCTION__ of the asserts in 0x2d6ea0,
// the function whose body they belong to; 0x2d7090 inlines it).  Everything else stays sub_.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/bound-frame.h"        // BoundFrame, Locator, RigidBody, UnkQ_Rotate
#include "unk/game-object.h"        // NdSimpleObject, NdLocatableObject
#include "unk/game-interactable.h"  // PushObject
#include "unk/game-player.h"        // g_15f5110
#include "unk/game-ai.h"            // sub_049c950
#include "unk/mat33.h"              // Unk_Mat33
#include "unk/nav.h"                // Unk_PlatformControl, TraversalActionPack, Unk_LoginChunkView
#include "unk/ndphys.h"             // cast jobs, _SimpleProbe, rigid-body velocity / impulse
#include "unk/level.h"              // EntitySpawner
#include "unk/spline.h"             // g_1643670, Unk_CatmullRom

#define PUSH_OBJECT_TAPS_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/interactable/push-object-taps.cpp"

static inline Unk_PlatformControl* Unk_Platform(PushObject* p)
{
    return (Unk_PlatformControl*)p->field_278;
}

static inline float Unk_Lane0(__m128 v) { return _mm_cvtss_f32(v); }
static inline float Unk_Lane1(__m128 v) { return _mm_cvtss_f32(_mm_movehdup_ps(v)); }
static inline float Unk_Lane2(__m128 v) { return _mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(v), 1))); }

// Z axis of a rotation quaternion (as inlined; same sequence as nd-script-funcs.cpp).
static inline __m128 Unk_QuatAxisZ(__m128 q)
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

// A registered traversal action pack that is reserved, or whose mutex has users.
static inline bool Unk_IsRegisteredTap(Unk_ActionPack* pAp)
{
    return pAp && pAp->m_type == Unk_ActionPack::kTraversalActionPack && sub_0877980(pAp);
}
static inline bool Unk_IsTapInUse(TraversalActionPack* pTap)
{
    if (pTap->vf_a8())
        return true;
    return pTap->m_pMutex && pTap->sub_08926c0() > 0;
}

// @func 0x002d3aa0
// INFERRED: unregisters the platform packs and re-enables them when bit 0x400 is set.
void PushObject::sub_02d3aa0()
{
    if (field_144b[1] & 0x20) {
        Unk_PlatformControl* pPlatform = Unk_Platform(this);
        if (pPlatform) {
            sub_08a2430(pPlatform, this);
            sub_08a1d10(pPlatform);
        }
        if (m_flags & 0x400) {
            sub_08a27b0(Unk_Platform(this), this, true);
            m_flags |= 0x8000;
        }
    }
}

// @func 0x002d3b00
void PushObject::sub_02d3b00()
{
    if (m_flags & 0x400) {
        sub_08a27b0(Unk_Platform(this), this, true);
        m_flags |= 0x8000;
    }
}

// @func 0x002d3b40
void PushObject::sub_02d3b40()
{
    if ((m_flags & 0x400) && (m_flags & 0x8000)) {
        sub_08a27b0(Unk_Platform(this), this, false);
        m_flags &= ~0x8000u;
    }
}

// @func 0x002d3b80
void PushObject::sub_02d3b80()
{
    const U32 flags = m_flags;
    if (flags & 0x200) {
        if (flags & 0x2000) {
            if (!sub_02d6080()) {
                Unk_PlatformControl* pPlatform = Unk_Platform(this);
                if (pPlatform)
                    sub_08a2430(pPlatform, this);
                m_flags &= ~0x3800u;
            }
        } else if (sub_02d3f20() && !(flags & 0x800)) {
            Unk_Vec4 a(_mm_setzero_ps());
            Unk_Vec4 b(_mm_setzero_ps());
            const bool found = sub_02d3f40(&a, &b);
            const U32 physical = m_flags & 0x10000;
            if (found) {
                if (physical) {
                    sub_02e7010(&a, &b);
                } else {
                    vf_528((U64)&a, (U64)&b, 0, 0xd5720872);
                    if (sub_02dcdc0())
                        sub_02e88e0();
                }
                sub_02d49f0();
            } else if (physical) {
                sub_02e66f0();
            }
        }
        if ((m_flags & 0x800800) != 0x800)
            return;
    } else if (!(flags & 0x800)) {
        return;
    }
    sub_02d3de0();
}

// @func 0x002d3de0
// INFERRED: cancels the root body's yaw rotation and horizontal velocity with one impulse.
void PushObject::sub_02d3de0()
{
    RigidBody* pBody = sub_02e1220(false);

    Unk_Vec4 angVel = sub_0909ab0(pBody);
    angVel.m = _mm_blend_ps(_mm_setzero_ps(), angVel.m, 0xe);              // x = 0
    angVel.m = _mm_blend_ps(angVel.m, _mm_setzero_ps(), 0x4);              // z = 0
    const Unk_Mat33 inertia = sub_0a6c8e0(pBody);
    const __m128 n = _mm_sub_ps(_mm_setzero_ps(), angVel.m);
    const float nx = Unk_Lane0(n), ny = Unk_Lane1(n), nz = Unk_Lane2(n);
    const float r0 = nx * inertia.m[0][0] + ny * inertia.m[0][1] + nz * inertia.m[0][2];
    const float r1 = nx * inertia.m[1][0] + ny * inertia.m[1][1] + nz * inertia.m[1][2];
    const float r2 = nx * inertia.m[2][0] + ny * inertia.m[2][1] + nz * inertia.m[2][2];

    Unk_Vec4 linVel = sub_0909b20(pBody);
    linVel.m = _mm_blend_ps(_mm_setzero_ps(), linVel.m, 0xd);             // y = 0
    const float mass = sub_0a6ca20(pBody);
    Unk_Vec4 linImpulse(_mm_mul_ps(_mm_sub_ps(_mm_setzero_ps(), linVel.m), _mm_set1_ps(mass)));
    Unk_Vec4 angImpulse(_mm_setr_ps(r0, r1, r2, r1));                     // w = y, as compiled
    sub_090bda0(pBody, linImpulse, angImpulse);
}

// @func 0x002d3f20
bool PushObject::sub_02d3f20() const
{
    return ((m_flags & 0x1000) | g_15f5110[0x266]) != 0;
}

// @func 0x002d6080
// INFERRED: true while a traversal action pack of the spawner (or its paired pack, slot +0x40)
// is in use.
bool PushObject::sub_02d6080()
{
    EntitySpawner* pSpawner = (EntitySpawner*)vf_138();
    if (!pSpawner)
        return false;
    for (Unk_LoginChunkView* pNode = (Unk_LoginChunkView*)pSpawner->m_pLoginChunks; pNode;
         pNode = pNode->m_pNext) {
        Unk_ActionPack* pAp = pNode->vf_18();
        if (!Unk_IsRegisteredTap(pAp))
            continue;
        if (Unk_IsTapInUse((TraversalActionPack*)pAp))
            return true;
        Unk_ActionPack* pOther = (Unk_ActionPack*)pAp->vf_40();
        if (Unk_IsRegisteredTap(pOther) && Unk_IsTapInUse((TraversalActionPack*)pOther))
            return true;
    }
    return false;
}

// @func 0x002d6180
void PushObject::sub_02d6180()
{
    Unk_PlatformControl* pPlatform = Unk_Platform(this);
    if (pPlatform)
        sub_08a2430(pPlatform, this);
    m_flags &= ~0x3800u;
}

// @func 0x002d61b0
// INFERRED: finds the closest spline of type 0x113ffabb within 6 m of the root locator and
// returns its end points in *pOut0 / *pOut1, pushed apart along the spline by `extend` (plus 1.5
// when the horizontal offsets of *pPos to the two ends are not perpendicular).
bool PushObject::sub_02d61b0(const Unk_Vec4* pPos, Unk_Vec4* pOut0, Unk_Vec4* pOut1, float extend)
{
    const Unk_Vec4 rootPos = sub_02e12a0().m_pos;
    Unk_Vec4 pos(rootPos);
    Unk_CatmullRom* splines[0x20];
    const U32 numSplines = sub_07827b0(&g_1643670, pos, splines, 0x20, 0x113ffabb, 0, 6.0f);
    if (numSplines == 0)
        return false;

    I32 best = -1;
    float bestDistSq = 3.4028235e38f;
    for (U32 i = 0; i != numSplines; i++) {
        Unk_CatmullRom* pSpline = splines[i];
        sub_0787b80(pSpline, &pos, -1, NULL);
        const Unk_CatmullRomParam param = sub_0786e20(pSpline);
        const Unk_Vec4 closest = sub_0786340(pSpline, param.m_segment, param.m_t);
        const __m128 d = _mm_sub_ps(closest.m, pos.m);
        const float distSq = Unk_Lane0(UnkV_HSum3(_mm_mul_ps(d, d)));
        if (bestDistSq > distSq)
            best = (I32)i;
        bestDistSq = distSq < bestDistSq ? distSq : bestDistSq;
    }
    if (best < 0)
        return false;

    Unk_CatmullRom* pSpline = splines[best];
    if (sub_0785870(pSpline) < 2)
        return false;
    const Unk_Vec4 p0 = sub_07855e0(pSpline, 0);
    const Unk_Vec4 p1 = sub_07855e0(pSpline, sub_0785870(pSpline) - 1);
    const __m128 d = _mm_sub_ps(p1.m, p0.m);
    const __m128 dir = UnkV_NormalizeOr(d, UnkV_Dot3(d, d), _mm_setzero_ps());
    const __m128 a = _mm_blend_ps(_mm_sub_ps(p0.m, pPos->m), _mm_setzero_ps(), 2);
    const __m128 b = _mm_blend_ps(_mm_sub_ps(p1.m, pPos->m), _mm_setzero_ps(), 2);
    const float dot = Unk_Lane0(UnkV_HSum3(_mm_mul_ps(a, b)));
    const float amount = dot != 0.0f ? extend + 1.5f : extend;
    const __m128 offset = _mm_mul_ps(dir, _mm_set1_ps(amount));
    pOut0->m = _mm_sub_ps(p0.m, offset);
    pOut1->m = _mm_add_ps(p1.m, offset);
    return true;
}

// @func 0x002d6460
// INFERRED: of the segments a->b and a->c take the longer; along the unit direction from the
// far end of the shorter one towards it ... returns a moved by the (non-positive) projection of
// the longer direction on that unit direction, or a itself when the projection is positive.
// (this is not read.)
Unk_Vec4 PushObject::sub_02d6460(const Unk_Vec4& a, const Unk_Vec4& b, const Unk_Vec4& c) const
{
    const __m128 ab = _mm_sub_ps(b.m, a.m);
    const __m128 abLenSq = UnkV_HSum3(_mm_mul_ps(ab, ab));
    const __m128 ac = _mm_sub_ps(c.m, a.m);
    const __m128 acLenSq = UnkV_HSum3(_mm_mul_ps(ac, ac));
    __m128 result = a.m;
    if (Unk_Lane0(acLenSq) > Unk_Lane0(abLenSq)) {
        const __m128 e = _mm_sub_ps(c.m, b.m);
        const __m128 eDir = UnkV_NormalizeOr(e, UnkV_Dot3(e, e), _mm_setzero_ps());
        const __m128 abDir = UnkV_NormalizeOr(ab, UnkV_Splat0(abLenSq), _mm_setzero_ps());
        const __m128 dot = UnkV_HSum3(_mm_mul_ps(eDir, abDir));
        if (!(Unk_Lane0(dot) > 0.0f))
            result = _mm_add_ps(a.m, _mm_mul_ps(eDir, UnkV_Splat0(dot)));
    } else {
        const __m128 e = _mm_sub_ps(b.m, c.m);
        const __m128 eDir = UnkV_NormalizeOr(e, UnkV_Dot3(e, e), _mm_setzero_ps());
        const __m128 acDir = UnkV_NormalizeOr(ac, UnkV_Splat0(acLenSq), _mm_setzero_ps());
        const __m128 dot = UnkV_HSum3(_mm_mul_ps(eDir, acDir));
        if (!(Unk_Lane0(dot) > 0.0f))
            result = _mm_add_ps(a.m, _mm_mul_ps(eDir, UnkV_Splat0(dot)));
    }
    return Unk_Vec4(result);
}

// @func 0x002d6670
void PushObject::sub_02d6670()
{
    Unk_PlatformControl* pPlatform = Unk_Platform(this);
    if (pPlatform)
        sub_08a2430(pPlatform, this);
}

// @func 0x002d6b60
bool PushObject::vf_558()
{
    if (!(m_flags & 0x200))
        return false;
    if (sub_02dcdc0())
        return false;
    if (vf_3f0())
        return false;
    if (m_flags & 0x10000)
        return false;
    return !(m_flags & 0x1000) && !g_15f5110[0x266];
}

// Probe result block handed to _SimpleProbe (file-local overlay: only the initialised members
// are known; same block as in behavior-interact-env-utils.cpp) [V 0x2d6d1f..0x2d6d4a].
struct Unk_PushProbeOut
{
    Unk_Vec4 field_00;      // +0x00 0
    Unk_Vec4 field_10;      // +0x10
    U64      field_20;      // +0x20 0
    float    field_28;      // +0x28 -1
    U32      field_2c;
    U32      field_30[7];   // +0x30..+0x4b 0
    U32      field_4c;
    U32      field_50;      // +0x50 0
    U32      pad_54[3];
};

// @func 0x002d6bd0
// INFERRED: true when a 0.5 m sphere swept 2 m backwards (-Z) from 1 m above the push position
// for the player (sub_02db0f0) hits nothing.
bool PushObject::vf_560(U64 a1)
{
    NdLocatableObject* pPlayer = (NdLocatableObject*)sub_049c950((Process*)a1);
    if (!pPlayer)
        return false;
    const Unk_Vec4 playerPos = pPlayer->m_boundFrame.GetLocatorWs().m_pos;
    BoundFrame frame = sub_02db0f0(playerPos);
    const Locator loc = frame.GetLocatorWs();
    Unk_Vec4 start(_mm_add_ps(UnkQ_Rotate(loc.m_rot.m, _mm_setr_ps(0.0f, 1.0f, 0.0f, 1.0f)), loc.m_pos.m));
    const __m128 back = _mm_sub_ps(_mm_setzero_ps(), Unk_QuatAxisZ(frame.GetLocatorWs().m_rot.m));
    const __m128 end = _mm_add_ps(_mm_add_ps(back, back), start.m);

    Unk_PushProbeOut out;
    out.field_00.m = _mm_setzero_ps();
    out.field_20 = 0;
    out.field_28 = -1.0f;
    for (int i = 0; i < 7; i++)
        out.field_30[i] = 0;
    out.field_50 = 0;
    Unk_ProbeFilter28 filter;
    filter.m_layers = 0x10001a;
    filter.field_08 = 0;
    filter.field_10 = this ? m_pHandle : NULL;
    filter.field_18 = this ? field_8c : 0;
    filter.field_20 = 0;
    sub_0923d00("", 0, "");
    Unk_Vec4 dir(_mm_sub_ps(end, start.m));
    return _SimpleProbe(&start, &dir, &out, &filter, 0.5f, false, 0, 0.0f) < 0.0f;
}

// @func 0x002d6e40
bool PushObject::vf_568()
{
    if (sub_02dcdc0())
        return false;
    if (vf_3f0())
        return false;
    if (m_flags & 0x10000)
        return false;
    return !(m_flags & 0x1000) && !g_15f5110[0x266];
}

static inline bool Unk_IsFinite(__m128 v)
{
    const __m128 inf = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    const __m128 e = _mm_and_ps(_mm_permute_ps(v, 0xa4), inf);
    return _mm_movemask_ps(_mm_cmpeq_ps(e, inf)) == 0;
}

// @func 0x002d6ea0
// Name: GatherMagnetProbes [string-evidence: __FUNCTION__ of its two asserts].  Reads the four
// probe results of the cast job; without pending results clears the result block.
void PushObject::GatherMagnetProbes(Unk_MagnetProbes& probes)
{
    if (probes.m_valid) {
        Unk_CastJob* pJob = (Unk_CastJob*)probes.m_job;
        for (int ii = 0; ii < 4; ii++) {
            const bool hit = sub_0937810(pJob, ii, 0);
            probes.m_hit[ii] = hit;
            if (hit) {
                sub_0937910(pJob, ii, 0, &probes.m_probeContactPt[ii], &probes.m_probeContactNorm[ii]);
                RECON_ASSERT(Unk_IsFinite(probes.m_probeContactPt[ii].m), "IsFinite(probes.m_probeContactPt[ii])",
                             PUSH_OBJECT_TAPS_FILE, "GatherMagnetProbes", 0x3f6);
                RECON_ASSERT(Unk_IsFinite(probes.m_probeContactNorm[ii].m), "IsFinite(probes.m_probeContactNorm[ii])",
                             PUSH_OBJECT_TAPS_FILE, "GatherMagnetProbes", 0x3f7);
            } else {
                probes.m_probeContactPt[ii].m = _mm_setzero_ps();
                probes.m_probeContactNorm[ii].m = _mm_setzero_ps();
            }
        }
    } else {
        // INFERRED: an inline reset of the result block (the stores cover +0x00, +0xe0..+0x1b3,
        // +0x1c0..+0x243).
        probes.m_valid = false;
        probes.field_e0.m = _mm_setzero_ps();
        for (int i = 0; i < 12; i++)
            probes.field_f0[i].m = _mm_setzero_ps();
        for (int i = 0; i < 4; i++)
            probes.m_hit[i] = false;
        for (int i = 0; i < 4; i++) {
            probes.m_probeContactPt[i].m = _mm_setzero_ps();
            probes.m_probeContactNorm[i].m = _mm_setzero_ps();
        }
        probes.field_240 = -1.0f;
    }
    probes.m_valid = false;
}
