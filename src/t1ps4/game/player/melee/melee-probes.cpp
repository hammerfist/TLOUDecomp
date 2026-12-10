// t1ps4/src/game/player/melee/melee-probes.cpp (TU 575, 0x5a89b0..0x5ae047, 26 functions;
// partially reconstructed).  Reconstruction by o55-gmel-1.  Path from the assert __FILE__ string
// in AddProbe ('m_numProbes < kMaxMeleeProbes').
//
// A melee probe set (class Unk_14c43f0, vtable 0x14c4400, 0x2ca0 bytes; layout in
// unk/game-player.h): vf_10 (0x5a9bf0) walks the NPCs (and, in network games, the other players)
// that are enemies of the given object and within the given distance, and for each of them kicks
// two sphere-cast jobs (AddProbe): one from the object towards the target and one back.  A probe
// (Probe::Init, 0x5aa670) opens 14 sphere probes: 0..2 along the line between the two objects
// (sub_05ab530), 3..4 in front of the target (sub_05aab50), 5..6 / 11..12 (sub_05aad60, not
// reconstructed), 7..10 to the sides (sub_05ab770, not reconstructed) and 13 along the source's
// up axis (sub_05ab380).  vf_18 gathers the results, vf_20 / vf_28 hand them out.  Roles [I].
//
// Not reconstructed (left for a later batch: long inlined vector / locator math that needs more
// time than this pass had): 0x5a89b0, 0x5a8af0, 0x5a9380, 0x5a94b0 (nav-mesh queries),
// 0x5aad60, 0x5ab770, 0x5abbd0, 0x5ac130, 0x5ac5a0, 0x5ad3c0, 0x5ad690.  They are declared as
// members in unk/game-player.h where the reconstructed code calls them.
//
// Names with evidence: AddProbe (__FUNCTION__ string), m_numProbes and kMaxMeleeProbes (assert
// text).  Everything else keeps placeholders.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"     // BoundFrame, Locator, UnkQ_Rotate
#include "unk/process.h"         // Process, Unk_ProcessFromHandle, sub_0a7f180
#include "unk/game-object.h"     // NdGameObject, Character, g_1645f10, sub_0927c10, sub_07c0330
#include "unk/ndphys.h"          // Unk_CastJob, sphere job entries (TU 958), Unk_ProbeFilter28
#include "unk/nav.h"             // sub_0866f70
#include "unk/game-ai.h"         // Unk_NpcManagerAccess, sub_00c9250, sub_049c950
#include "unk/game-net.h"        // Unk_ScopedProcessWriteLock, trackers, g_15d5d40, Unk_NetHandleOf
#include "unk/gamelib-player.h"  // sub_07f9960
#include "unk/game-player.h"     // Unk_14c43f0 and its records

#define MELEE_PROBES_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/melee/melee-probes.cpp"

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))
#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

// Cross product through yzx shuffles: (a * b.yzx - a.yzx * b).yzx.
static inline __m128 Unk_MeleeCross(__m128 a, __m128 b)
{
    return _mm_permute_ps(_mm_sub_ps(_mm_mul_ps(a, _mm_permute_ps(b, 9)), _mm_mul_ps(_mm_permute_ps(a, 9), b)), 9);
}

// The sphere job's constructor / destructor, as member constructors of the probe records.
inline Unk_MeleeCastJob::Unk_MeleeCastJob() { sub_0936f00((Unk_CastJob*)m_job); }
inline Unk_MeleeCastJob::~Unk_MeleeCastJob() { sub_0927c10((Unk_CastJob*)m_job); }

// @func 0x005a97b0
// Factory (caller sub_05fc8d0, TU 598).
Unk_14c43f0* sub_05a97b0()
{
    return new Unk_14c43f0;
}

// @func 0x005a97e0 sym=_ZN11Unk_14c43f0C2Ev
Unk_14c43f0::Unk_14c43f0()
{
    m_numProbes = 0;
}

// @func 0x005a9bc0 sym=_ZN11Unk_14c43f0D1Ev
// @func 0x005a9bd0 sym=_ZN11Unk_14c43f0D0Ev
// @func 0x005aa480 sym=_ZN11Unk_14c43f0D2Ev
// The destructor only runs the member destructors (the 16 cast jobs, last first).
Unk_14c43f0::~Unk_14c43f0()
{
}

// @func 0x005a9bf0
// Rebuild the probes around pSelf: every NPC that is an enemy of pSelf (faction table), passes the
// NPC's own checks and is within maxDist, then (network games) every other player, until
// kMaxMeleeProbes probes are open.  Each target takes two probes (AddProbe).
void Unk_14c43f0::vf_10(NdGameObject* pSelf, Unk_MeleeProbeTarget* pTargets, uint32_t numTargets, float maxDist)
{
    Unk_ScopedProcessWriteLock lock("", 0, "");
    m_numProbes = 0;
    Unk_Vec4 pos = pSelf->m_boundFrame.GetLocatorWs().m_pos;

    Unk_NpcManagerAccess access;
    for (U32 i = 0; i < access.m_pMgr->m_numNpc && m_numProbes < kMaxMeleeProbes; i++) {
        Character* pNpc = (Character*)sub_00c9250(access.m_pMgr, i);
        if (!pNpc)
            continue;
        void* pCtrl = pNpc->field_3e8;
        if (UNK_VCALL(bool, pCtrl, 0x28)(pCtrl) && sub_07c0330(pNpc))
            continue;
        void* pObj = UNK_AT(void*, UNK_AT(void*, UNK_AT(void*, pNpc, 0x610), 0x8), 0x18);
        void* pRes = UNK_VCALL(void*, pObj, 0xe0)(pObj);
        if (UNK_VCALL(bool, pRes, 0x98)(pRes))
            continue;
        if (!g_1645f10.sub_07ce550(pSelf->field_178, pNpc->field_178))
            continue;
        if (!UNK_VCALL(I32, pNpc, 0xd60, const Unk_Vec4*)(pNpc, &pos))
            continue;
        Unk_Vec4 npcPos = pNpc->m_boundFrame.GetLocatorWs().m_pos;
        __m128 d = _mm_sub_ps(npcPos.m, pos.m);
        if (_mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d))) > maxDist)
            continue;
        AddProbe(pSelf, pNpc, &pos, pTargets, numTargets);
    }

    if (Unk_NetIsNetGame()) {
        Unk_NetPlayerTracker* pMe = sub_03f42e0(g_15d5d40, pSelf);
        for (U32 i = 0; i < 8; i++) {   // INFERRED: 8 = player slots of the net game manager
            if (m_numProbes > kMaxMeleeProbes - 1)
                break;
            Unk_NetPlayerTracker* pTracker = sub_03ec900(g_15d5d40, i);
            if (!pTracker || pTracker == pMe)
                continue;
            if (!pTracker->vf_20(false))
                continue;
            if (sub_0384e30(pTracker))
                continue;
            NdGameObject* pPlayer = (NdGameObject*)Unk_ProcessFromHandle(pTracker->field_08, pTracker->field_10);
            if (!pPlayer)
                continue;
            if (!g_1645f10.sub_07ce550(pSelf->field_178, pPlayer->field_178))
                continue;
            Unk_Vec4 playerPos = pPlayer->m_boundFrame.GetLocatorWs().m_pos;
            __m128 d = _mm_sub_ps(playerPos.m, pos.m);
            if (_mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d))) > maxDist)
                continue;
            AddProbe(pSelf, pPlayer, &pos, pTargets, numTargets);
        }
    }
}

// @func 0x005aa060
// Collect the result of every open probe into m_results, then post-process each result.
void Unk_14c43f0::vf_18()
{
    for (U32 i = 0; i < m_numProbes; i++) {
        m_results[i].m_result = m_probes[i].sub_05ac130(0, 0);
        m_results[i].m_hSource = m_probes[i].m_hSource;
        m_results[i].m_hTarget = m_probes[i].m_hTarget;
    }
    for (U32 i = 0; i < m_numProbes; i++)
        m_results[i].sub_05abbd0();
}

// @func 0x005aa220
// Copy up to `max` results into pOut; returns how many.
int32_t Unk_14c43f0::vf_20(Unk_MeleeProbeResult* pOut, int32_t max)
{
    int32_t i;
    for (i = 0; i < max && (U32)i < m_numProbes; i++)
        m_results[i].sub_05ad690(&pOut[i], false);
    return i;
}

// @func 0x005aa2b0
// Result of the probe from pSource to pTarget (a default-constructed result when there is none).
// The fourth argument (r8) is never read.
Unk_MeleeProbeResult Unk_14c43f0::vf_28(NdGameObject* pSource, NdGameObject* pTarget, uint64_t unused, bool flag)
{
    Unk_MeleeProbeResult result;
    for (U32 i = 0; i < m_numProbes; i++) {
        Result& r = m_results[i];
        if ((NdGameObject*)Unk_ProcessFromHandle(r.m_hTarget.m_pRec, r.m_hTarget.m_id) == pTarget &&
            (NdGameObject*)Unk_ProcessFromHandle(r.m_hSource.m_pRec, r.m_hSource.m_id) == pSource) {
            r.sub_05ad690(&result, flag);
            return result;
        }
    }
    return result;
}

// @func 0x005aa560
// Open and kick the two probes of one target: pSelf -> pTarget, then pTarget -> pSelf.
void Unk_14c43f0::AddProbe(NdGameObject* pSelf, NdGameObject* pTarget, const Unk_Vec4* pPos,
                           Unk_MeleeProbeTarget* pTargets, uint32_t numTargets)
{
    Probe& there = m_probes[m_numProbes];
    there.Init(pSelf, pTarget, pPos, pTargets, numTargets);
    sub_09370e0((Unk_CastJob*)there.m_job.m_job, "", 0, "", 0);
    m_numProbes++;
    RECON_ASSERT(m_numProbes < kMaxMeleeProbes, "m_numProbes < kMaxMeleeProbes", MELEE_PROBES_FILE, "AddProbe",
                 0x404);

    Probe& back = m_probes[m_numProbes];
    Unk_Vec4 targetPos = pTarget->m_boundFrame.GetLocatorWs().m_pos;
    back.Init(pTarget, pSelf, &targetPos, pTargets, numTargets);
    sub_09370e0((Unk_CastJob*)back.m_job.m_job, "", 0, "", 0);
    m_numProbes++;
}

// @func 0x005aa670
// Set up one probe: handles of both objects, the source position, then the 14 sphere probes.
void Unk_14c43f0::Probe::Init(NdGameObject* pSource, NdGameObject* pTarget, const Unk_Vec4* pPos,
                              Unk_MeleeProbeTarget* pTargets, uint32_t numTargets)
{
    Unk_ProcessHandle hTarget = Unk_NetHandleOf(pTarget);
    m_hTarget.m_pRec = hTarget.m_pRec;
    m_hTarget.m_id = hTarget.m_id;
    Unk_ProcessHandle hSource = Unk_NetHandleOf(pSource);
    m_hSource.m_pRec = hSource.m_pRec;
    m_hSource.m_id = hSource.m_id;
    m_pos = *pPos;

    Unk_CastJob* pJob = (Unk_CastJob*)m_job.m_job;
    if (sub_0937210(pJob))
        sub_0937230(pJob);
    sub_0936fc0(pJob, 14, 1, 0x1000, 7, NULL, 0);

    sub_05aa910(pSource, pTarget);
    sub_05aab50(pSource, pTarget, Unk_Vec4(_mm_sub_ps(pTarget->m_boundFrame.GetLocatorWs().m_pos.m, m_pos.m)));
    sub_05aad60(m_pos, pTarget->m_boundFrame.GetLocatorWs().m_pos, pTargets, numTargets);

    Unk_Vec4 targetPos = pTarget->m_boundFrame.GetLocatorWs().m_pos;
    const __m128 up = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    __m128 d = _mm_sub_ps(targetPos.m, m_pos.m);
    __m128 dir = UnkV_NormalizeOr(d, UnkV_Dot3(d, d), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
    __m128 side = Unk_MeleeCross(up, dir);
    sub_05ab770(targetPos, Unk_Vec4(side), 7, 8, pTargets, numTargets);
    sub_05ab770(targetPos, Unk_Vec4(_mm_sub_ps(_mm_setzero_ps(), side)), 9, 10, pTargets, numTargets);

    sub_05ab380(pTarget->m_boundFrame.GetLocatorWs().m_pos, m_pos, pSource);
}

// @func 0x005aa910
// Probes 0..2: from the source to the target, 1 m up (the source's edge frame when it has one
// in state 0xd69dcc37), the centre line and two lines offset 0.75 to either side.
void Unk_14c43f0::Probe::sub_05aa910(NdGameObject* pSource, NdGameObject* pTarget)
{
    const __m128 up = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    Unk_Vec4 to = _mm_add_ps(up, pTarget->m_boundFrame.GetLocatorWs().m_pos.m);
    Unk_Vec4 from = _mm_add_ps(up, m_pos.m);
    Process* pOwner = sub_049c950(pSource);
    if (pOwner && sub_0a7f180(pOwner, 0xd69dcc37)) {
        Unk_Vec4 v = _mm_add_ps(sub_044cfb0(pOwner)->GetLocatorWs().m_pos.m, up);
        to = _mm_blend_ps(to.m, v.m, 2);
        from = v;
    }

    __m128 d = _mm_sub_ps(to.m, from.m);
    __m128 c = Unk_MeleeCross(d, up);
    __m128 side = UnkV_NormalizeOr(c, UnkV_Dot3(c, c), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));

    Unk_ProcessHandle h = UNK_VCALL(Unk_ProcessHandle, pTarget, 0x828)(pTarget);
    bool valid = false;
    if (h.m_pRec && h.m_id) {
        Process* p = h.m_pRec->m_pProcess;
        valid = p ? p->field_8c == h.m_id : false;
    }

    sub_05ab530(0, from, to, valid);
    side = _mm_mul_ps(side, _mm_set1_ps(0.75f));
    sub_05ab530(1, Unk_Vec4(_mm_add_ps(side, from.m)), to, valid);
    sub_05ab530(2, Unk_Vec4(_mm_sub_ps(from.m, side)), to, valid);
}

// @func 0x005aab50
// Probes 3 and 4 in front of the target: horizontal along `dir` (length g_15202f8), then from
// that point downwards-forwards (length g_15202fc + 0.75).
void Unk_14c43f0::Probe::sub_05aab50(NdGameObject* pSource, NdGameObject* pTarget, Unk_Vec4 dir)
{
    __m128 flat = _mm_blend_ps(dir.m, _mm_setzero_ps(), 0xa);
    __m128 n = UnkV_NormalizeOr(flat, UnkV_Dot3(flat, flat), dir.m);

    Unk_Vec4 start = _mm_add_ps(pTarget->m_boundFrame.GetLocatorWs().m_pos.m, _mm_setr_ps(0.0f, 1.0f, 0.0f, 1.0f));
    Unk_Vec4 end = _mm_add_ps(start.m, _mm_mul_ps(_mm_set1_ps(g_15202f8), n));
    Unk_CastJob* pJob = (Unk_CastJob*)m_job.m_job;
    sub_0937240(pJob, 3, &start, &end);
    Unk_ProcessHandle h = Unk_NetHandleOf(pTarget);
    sub_09373f0(pJob, 3, 0x10001a, 0, &h);
    sub_09372b0(pJob, 3, 0.25f);

    Unk_Vec4 start2 = _mm_add_ps(_mm_mul_ps(n, _mm_set1_ps(g_15202f8)), start.m);
    Unk_Vec4 end2 = _mm_add_ps(start2.m, _mm_mul_ps(_mm_sub_ps(n, _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f)),
                                                    _mm_set1_ps(g_15202fc + 1.0f - 0.25f)));
    sub_0937240(pJob, 4, &start2, &end2);
    Unk_ProcessHandle h2 = Unk_NetHandleOf(pTarget);
    sub_09373f0(pJob, 4, 0x10001a, 0, &h2);
    sub_09372b0(pJob, 4, 0.25f);
}

// @func 0x005ab380
// Probe 13 along the source's up axis (player collision up vector, else the game object's
// vf_890 vector rotated into world space, else +Y).
void Unk_14c43f0::Probe::sub_05ab380(Unk_Vec4 targetPos, Unk_Vec4 sourcePos, NdGameObject* pSource)
{
    Unk_ProbeFilter28 filter;
    filter.m_layers = 0x10001a;
    filter.field_08 = 0;
    filter.field_10 = NULL;
    filter.field_18 = 0;
    filter.field_20 = 0;

    __m128 up;
    if (Process* pPlayer = sub_049c990(pSource)) {
        up = sub_07f9960((U8*)pPlayer + 0x1e30).m;
    } else if (NdGameObject* pObj = sub_0866f70(pSource)) {
        const Locator* pParent = pObj->m_boundFrame.GetParentSpace();
        Unk_Vec4 v = UNK_VCALL(Unk_Vec4, pObj, 0x890)(pObj);
        up = UnkQ_Rotate(pParent->m_rot.m, v.m);
    } else {
        up = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    }

    const __m128 half = _mm_setr_ps(0.0f, 0.5f, 0.0f, 0.5f);
    sourcePos = _mm_add_ps(_mm_sub_ps(sourcePos.m, _mm_mul_ps(up, _mm_set1_ps(0.5f))), half);
    Unk_Vec4 base = sourcePos;
    sourcePos = _mm_add_ps(_mm_mul_ps(up, _mm_set1_ps(0.15f)), sourcePos.m);
    Unk_Vec4 start = _mm_add_ps(sourcePos.m, half);
    Unk_Vec4 end = _mm_add_ps(_mm_sub_ps(targetPos.m, base.m), sourcePos.m);

    Unk_CastJob* pJob = (Unk_CastJob*)m_job.m_job;
    sub_0937240(pJob, 13, &start, &end);
    sub_09375a0(pJob, 13, &filter);
    sub_09372b0(pJob, 13, 0.5f);
}

// @func 0x005ab530
// Probe i between `from` and `to`, both ends pulled in by 0.2 along the line; radius 0.2.  The
// target's owner (sub_049c950) decides which of the two processes the probe ignores, and the
// layer mask depends on targetValid and the net game state.
void Unk_14c43f0::Probe::sub_05ab530(int32_t i, const Unk_Vec4& from, const Unk_Vec4& to, bool targetValid)
{
    __m128 d = _mm_sub_ps(to.m, from.m);
    __m128 n = UnkV_NormalizeOr(d, UnkV_Dot3(d, d), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
    __m128 off = _mm_mul_ps(n, _mm_set1_ps(0.2f));
    Unk_Vec4 start = _mm_add_ps(from.m, off);
    Unk_Vec4 end = _mm_sub_ps(to.m, off);
    Unk_CastJob* pJob = (Unk_CastJob*)m_job.m_job;
    sub_0937240(pJob, i, &start, &end);

    Process* pOwner = sub_049c950(Unk_ProcessFromHandle(m_hTarget.m_pRec, m_hTarget.m_id));
    U32 layers = targetValid ? 0x10001a : 0x1000da;
    layers = sub_03eb190() ? layers & 0x10005a : layers;
    const Unk_MeleeHandle& hIgnore = pOwner ? m_hSource : m_hTarget;
    Unk_ProcessHandle ignore = Unk_NetHandleOf(Unk_ProcessFromHandle(hIgnore.m_pRec, hIgnore.m_id));
    sub_09373f0(pJob, i, layers, 0, &ignore);
    sub_09372b0(pJob, i, 0.2f);
}
