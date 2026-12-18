// t1ps4/src/game/interactable/push-object-taps.cpp (TU 361, 0x2d3aa0..0x2d7912, 19 functions).
// Reconstruction by o55-gint-1.  Path from the assert strings ('IsFinite(probes.m_probeContactPt[ii])'
// in GatherMagnetProbes).
//
// PushObject (type record, vtable 0x14a3ab0, parent NdSimpleObject; unk/game-interactable.h):
// traversal action packs ("taps") carried by a push object's spawner, its platform control
// (NdGameObject +0x278, platform-control.cpp), the bodies' horizontal motion and yaw rotation,
// and the magnet probes.  The class layout belongs to push-object.cpp (TU 363).
//
// gp2 added TAP selection and registration and both magnet probe jobs.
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
    // Q14: Combine bit 12 of m_flags with the global setting as a byte.
    const U8 flags = reinterpret_cast<const U8*>(&m_flags)[1];
    const U8 mask = flags & 0x10;
    return (mask | g_15f5110[0x266]) != 0;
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
        float splineParam=sub_0787b80(pSpline, &pos, -1, NULL);
        const Unk_CatmullRomParam param = sub_0786e20(pSpline,splineParam);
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

#include "unk/interaction-math.h"
using namespace Unk_Interaction;
extern Unk_ProcessHandle g_1579d40;

// @func 0x002d6690
void PushObject::sub_02d6690()
{
    auto* platform=Unk_Platform(this);
    if (!platform) return;
    sub_08a2430(platform,this);
    Unk_ActionPack* packs[16];
    U32 n=sub_08a2730(platform,this,packs,16);
    U32 bind=vf_190();
    auto height=[](Unk_ActionPack* pack) {
        V delta=at<V>(pack,0x150)-at<V>(pack,0x160);
        auto loc=at<BoundFrame>(pack,0x20).GetLocatorWs();
        return y(rotate(loc.m_rot.m,delta));
    };
    for (U32 i=0;i<n;++i)
        sub_08a1390(platform,packs[i],height(packs[i])>0 ? 0 : bind,true);
    auto* npc=(Character*)resolve(&g_1579d40,0);
    if (!npc) return;
    for (U32 i=0;i<n;++i) {
        auto* tap=(TraversalActionPack*)packs[i];
        if ((at<U8>(tap,0xb4)&1) || !sub_0877980(tap)) continue;
        float h=height(tap);
        if (!(h>0 || h<0)) continue;
        V pos=h>0 ? sub_0899d50(tap).m : tap->sub_0891040().m;
        auto* parent=npc->m_boundFrame.GetParentSpace();
        Unk_Vec4 local=rotate(conjugate(parent->m_rot.m),pos-parent->m_pos.m);
        if (sub_08681a0(npc)->sub_089f960(local) || sub_08681a0(npc)->sub_089f900(local))
            tap->vf_50();
    }
}

// @func 0x002d7090 sym=_ZN10PushObject11sub_02d7090Ev
void PushObject::sub_02d7090()
{
    if (!(m_flags&0x40000)) return;
    auto& sides=at<Unk_MagnetProbes>(this,0x7a0);
    auto& ground=at<Unk_MagnetProbes>(this,0x9f0);
    GatherMagnetProbes(sides);
    GatherMagnetProbes(ground);
    auto root=sub_02e12a0();
    float h=at<float>(this,0xc40);
    V offset=_mm_setr_ps(0,h,0,h);
    Unk_Vec4 corners[4];
    sub_02e3b40(corners,nullptr);
    auto kick=[&](Unk_MagnetProbes& probes,bool vertical,float distance) {
        auto* job=(Unk_CastJob*)probes.m_job;
        if (probes.m_valid && sub_0937210(job)) sub_0937230(job);
        probes.field_e0=root.m_pos.m+offset;
        sub_0936fc0(job,4,1,0,8,nullptr,0);
        probes.m_valid=true;
        V half=UnkV_RecipNR(splat(2));
        for (int i=0;i<4;i++) {
            V pos=(corners[i].m+corners[(i+1)&3].m)*half+offset;
            V dir=unit(_mm_blend_ps(pos-probes.field_e0.m,zero(),10));
            auto& start=probes.field_f0[i];
            auto& end=probes.field_f0[i+4];
            if (vertical) {
                V down=_mm_setr_ps(0,-1,0,-1);
                probes.field_f0[i+8]=down;
                V from=pos+dir*splat(1.5f);
                start=from-down*splat(distance);
                end=from+down*splat(distance);
            } else {
                probes.field_f0[i+8]=dir;
                start=pos;
                end=pos+dir*splat(2.5f);
            }
            probes.field_240=.02f;
            sub_09372b0(job,i,.02f);
            sub_0937240(job,i,&start,&end);
            Unk_ProcessHandle ignore={};
            sub_09373f0(job,i,2,0,&ignore);
        }
        sub_09370e0(job,"",0,"",0);
    };
    kick(sides,false,0);
    if (m_flags&0x200) kick(ground,true,at<float>(this,0xc44));
}

#include "unk/region.h"
namespace {
float tapDistanceSq(V a,V b)
{
    V delta=a-b;
    return dot(delta,delta);
}

V adjustAlongSpline(V pos,V a,V b)
{
    if (tapDistanceSq(pos,b)>tapDistanceSq(pos,a)) {
        V dir=unit(b-a);
        float t=dot(dir,unit(a-pos));
        if (t<=0) pos+=dir*splat(t);
    } else {
        V dir=unit(a-b);
        float t=dot(dir,unit(b-pos));
        if (t<=0) pos+=dir*splat(t);
    }
    return pos;
}
}

// @func 0x002d3f40
bool PushObject::sub_02d3f40(Unk_Vec4* pA,Unk_Vec4* pB)
{
    auto& side=at<Unk_MagnetProbes>(this,0x7a0);
    auto& ground=at<Unk_MagnetProbes>(this,0x9f0);
    if (!side.m_valid || !ground.m_valid || !resolve(this,0x680)) return false;
    auto* spawner=slot<void*>(this,0x138);
    auto* level=spawner ? at<Level*>(spawner,0x58) : nullptr;
    if (!level || !valid(&g_1579d40,0)) return false;
    auto root=sub_02e12a0().m_pos;
    auto* region=at<Unk_RegionHandle>(this,0x728).sub_0808340();
    if (region && !sub_0807b90(region,&root,nullptr,false,false,nullptr,.5f)) return false;
    auto* npc=(Character*)resolve(&g_1579d40,0);
    if (U32 id=at<U32>(this,0x6f8)) {
        auto* item=ptr(spawner,0x80);
        while (item) {
            auto* pack=slot<void*>(item,0x18);
            if (pack && at<U32>(pack,8)==0xac710201 && at<U32>(pack,0x190)==id) break;
            item=ptr(item,8);
        }
        if (!item) return false;
    }
    auto pos=world(sub_07dbfd0(resolve(this,0x680))).m_pos;
    Unk_Vec4 a,b;
    bool useSpline=sub_02d61b0(&pos,&a,&b,1);
    for (int i=0;i<4;i++) {
        if (!side.m_hit[i] || !ground.m_hit[i]) continue;
        V contact=side.m_probeContactPt[i].m;
        if (tapDistanceSq(side.field_f0[i].m,contact)>1) continue;
        V normal=unit(flat(side.m_probeContactNorm[i].m));
        V delta=_mm_blend_ps(contact-root.m,zero(),10);
        V anchor=root.m+normal*splat(-.2f-dot(zero()-normal,delta));
        if (useSpline) anchor=adjustAlongSpline(anchor,a.m,b.m);
        V q=sub_0c6e230(normal,_mm_setr_ps(0,1,0,1),true).m;
        V offset=zero()-forward();
        Locator loc(anchor,q);
        Unk_FindNavMeshParams search={};
        search.m_pos=anchor+rotate(q,offset);
        search.m_radius=.5f;
        search.m_yThreshold=2.5f;
        sub_089a6e0(g_1520860,&search);
        if (search.m_pMesh && search.m_pPoly)
            level=sub_079f680(at<Unk_LevelMgr*>(&g_1524a70,0x48),at<U32>(search.m_pMesh,0x30));
        Unk_ApRegisterParams params;
        params.pLevel=level;
        params.m_bindSpawnerId=0;
        params.field_0c=1;
        params.field_0d=0;
        params.m_radius=.35f;
        params.m_yThreshold=2.5f;
        params.m_offset=offset;
        Unk_NavPoly* poly=nullptr;
        BoundFrame frame(loc,Unk_Binding());
        if (!sub_08935a0(params,&frame,&poly)) continue;
        Locator parent=*npc->m_boundFrame.GetParentSpace();
        if (slot<void*>(npc,0x438)!=this) {
            Unk_Vec4 local=rotate(conjugate(parent.m_rot.m),loc.m_pos.m+rotate(loc.m_rot.m,offset)-parent.m_pos.m);
            if (sub_08681a0(npc)->sub_089f960(local) || sub_08681a0(npc)->sub_089f900(local)) continue;
        }
        *pA=anchor;
        *pB=zero()-normal;
        return true;
    }
    return false;
}

#include "unk/state-script.h"
void sub_0898520(void*,const void*);
void sub_00ad680(Character*,void*,I32,bool,bool);

namespace {
Unk_ApRegisterParams tapParams(Level* level,U32 id,bool require,V offset)
{
    Unk_ApRegisterParams params;
    params.pLevel=level;
    params.m_bindSpawnerId=id;
    params.field_0c=1;
    params.field_0d=require;
    params.m_yThreshold=1;
    params.m_offset=offset;
    return params;
}

bool tapAllowed(Unk_ApRegisterParams params,const Locator& loc,V secondary)
{
    params.m_radius=.25f;
    params.field_30=secondary;
    BoundFrame frame(loc,Unk_Binding());
    Unk_NavPoly* poly=nullptr;
    return sub_08935a0(params,&frame,&poly);
}

void tapLevel(Level*& level,const Locator& loc,V offset)
{
    Unk_FindNavMeshParams q={};
    q.m_pos=loc.m_pos.m+rotate(loc.m_rot.m,offset);
    q.m_radius=.5f;
    q.m_yThreshold=2.5f;
    sub_089a6e0(g_1520860,&q);
    if (q.m_pMesh && q.m_pPoly)
        level=sub_079f680(at<Unk_LevelMgr*>(&g_1524a70,0x48),at<U32>(q.m_pMesh,0x30));
}

BoundFrame platformEnd(const Locator& root,V direction,Unk_PlatformControl* platform)
{
    V normal=axisY(root.m_rot.m);
    V right=unit(cross(normal,direction));
    Unk_Mat44 m;
    m.row[0]=_mm_blend_ps(right,zero(),8);
    m.row[1]=_mm_blend_ps(normal,zero(),8);
    m.row[2]=_mm_blend_ps(cross(right,normal),zero(),8);
    m.row[3]=_mm_blend_ps(root.m_pos.m,identity(),8);
    Unk_Vec4 rot;
    sub_0cd1060(&rot,m);
    Locator loc(m.row[3].m,rot.m);
    return BoundFrame(loc,Unk_Binding(platform->m_hBody.ToBody()));
}

void commitTap(PushObject* p,TraversalActionPack* tap,int offset)
{
    sub_0898520(&at<U32>(p,offset),tap);
    p->m_flags=(p->m_flags&~0x1000800)|0x800;
    Unk_BoxedValue nil={};
    sub_0777390(&g_1642b90,0x217c3126,&nil,&nil,&nil,&nil);
}

class TapCast {
public:
    alignas(16) U8 job[0xd0];
    TapCast(){sub_0935bc0((Unk_CastJob*)job);}
    ~TapCast(){sub_0927c10((Unk_CastJob*)job);}
};
}

// @func 0x002d49f0
void PushObject::sub_02d49f0()
{
    auto* spawner=slot<void*>(this,0x138);
    if (!spawner) return;
    auto* level=at<Level*>(spawner,0x58);
    auto* platform=Unk_Platform(this);
    if (!level || !platform) return;
    auto pack=[](void* item)->TraversalActionPack* {
        auto* ap=slot<Unk_ActionPack*>(item,0x18);
        return ap && ap->m_type==Unk_ActionPack::kTraversalActionPack ? (TraversalActionPack*)ap : nullptr;
    };
    if (m_flags&0x800) {
        for (void* it=ptr(spawner,0x80);it;it=ptr(it,8)) {
            auto* tap=pack(it);
            if (tap && sub_0877980(tap)) tap->m_frame.GetLocatorWs();
        }
        return;
    }
    if ((m_flags&0x50000)!=0x50000 || !resolve(this,0x680) || field_6fc==1) return;
    auto root=sub_02e12a0();
    auto* region=at<Unk_RegionHandle>(this,0x728).sub_0808340();
    if (region && !sub_0807b90(region,&root.m_pos,nullptr,false,false,nullptr,.5f)) return;
    auto& side=at<Unk_MagnetProbes>(this,0x7a0);
    auto& ground=at<Unk_MagnetProbes>(this,0x9f0);
    Locator magnet(zero(),identity());
    I32 index=-1;
    if (!sub_02dea50(&side,&ground,&at<Unk_Vec4>(this,0x710),field_6fc,&magnet,&index,-.9f,at<float>(this,0xc48))) return;
    auto* npc=(Character*)resolve(&g_1579d40,0);
    if (!npc) return;
    auto pos=world(sub_07dbfd0(resolve(this,0x680))).m_pos;
    Unk_Vec4 a,b;
    if (sub_02d61b0(&pos,&a,&b,0)) {
        V dir=unit(b.m-a.m);
        if (dot(dir,unit(a.m-root.m_pos.m))<0 && dot(zero()-dir,unit(b.m-root.m_pos.m))<0)
            return;
    }

    auto* otherLevel=level;
    for (void* it=ptr(spawner,0x80);it;it=ptr(it,8)) {
        auto* tap=pack(it);
        if (!tap || at<U32>(tap,0x190)!=at<U32>(this,0x6f8)) continue;
        Locator registration=GetActionPackRegistrationLocWs(platform,tap);
        auto current=tap->m_frame.GetLocatorWs();
        V forwardAxis=axisZ(current.m_rot.m);
        bool incoming=dot(current.m_pos.m-root.m_pos.m,forwardAxis)<0;
        if (m_flags&0x40000) {
            double facing=dot(forwardAxis,field_710);
            if (incoming ? facing>-.866 : facing<.866) continue;
        }
        V offset=at<V>(tap,0x10);
        V dest=tap->m_destOffset.m;
        auto unregister=[&](){if (sub_0877980(tap)) tap->vf_50();};
        if (incoming) {
            tapLevel(otherLevel,magnet,offset);
            auto params=tapParams(otherLevel,0,true,offset);
            if (!tapAllowed(params,magnet,dest)) continue;
            if (slot<void*>(npc,0x438)!=this) npc->m_boundFrame.GetParentSpace();
            unregister();
            tap->m_frame=BoundFrame(magnet,Unk_Binding());
            if (!tap->TryRegisterSelf(params)) { unregister(); continue; }
            tap->m_destFrame=platformEnd(root,zero()-side.field_f0[index+8].m,platform);
            commitTap(this,tap,0xd0c);
            sub_02e66f0();
            sub_02dca30();
            return;
        }

        BoundFrame source(current,Unk_Binding());
        Unk_Vec4 target=sub_0891b00(&source,tap->m_destOffset,at<float>(tap,0x1a8));
        Locator landing(target.m,product(registration.m_rot.m,_mm_setr_ps(0,1,0,0)));
        V back=_mm_setr_ps(0,0,-.5f,0);
        tapLevel(otherLevel,landing,back);
        if (!tapAllowed(tapParams(otherLevel,0,false,back),landing,zero())) continue;
        auto params=tapParams(level,field_a8,true,offset);
        if (!tapAllowed(params,registration,dest)) continue;
        unregister();
        tap->m_frame=platformEnd(root,side.field_f0[index+8].m,platform);
        if (!tap->TryRegisterSelf(params)) { unregister(); continue; }
        V vertical=_mm_blend_ps(zero(),zero()-dest,2);
        Locator end(magnet.m_pos.m+rotate(magnet.m_rot.m,vertical),
                    product(magnet.m_rot.m,_mm_setr_ps(0,1,0,0)));
        tap->m_destFrame=BoundFrame(end,Unk_Binding());

        Unk_Vec4 probe=tap->sub_0891040();
        TapCast cast;
        Unk_Vec4 start=probe.m+_mm_setr_ps(0,.75f,0,0);
        V finish=probe.m+_mm_setr_ps(0,-.75f,0,0);
        alignas(16) U8 result[0x60]={},filter[0x30]={};
        at<float>(result,0x28)=-1;
        at<U64>(filter)=0x10001a;
        at<void*>(filter,16)=m_pHandle;
        at<U32>(filter,24)=field_8c;
        sub_0923d00("",0,"");
        Unk_Vec4 direction=finish-start.m;
        float hit=_SimpleProbe(&start,&direction,result,filter,0,false,0,0);
        if (hit<0) continue;
        at<float>(tap,0x1a8)+=.75f-2*(hit*.75f);
        tap->sub_0891040();
        commitTap(this,tap,0xd10);
        auto* rider=(Character*)sub_02dcdc0();
        if (rider && ptr(rider,0x610)) sub_00ad680(rider,tap,1,true,false);
        if (auto* user=resolve(this,0x680)) {
            Unk_BoxedValue ret={},nil={};
            sub_0a71ca0(&ret,m_pHandle,field_8c,0x6a2005f0,user->m_pHandle,user->field_8c,&nil,&nil,&nil,&nil);
        }
        sub_02e66f0();
        sub_02dca30();
        sub_02e88e0();
        return;
    }
}
