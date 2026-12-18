#include <math.h>
// t1ps4/src/game/player/melee/melee-probes.cpp (TU 575, 0x5a89b0..0x5ae047, 26 functions;
// reconstructed).  Reconstruction by o55-gmel-1 and player10.  Path from the assert __FILE__ string
// in AddProbe ('m_numProbes < kMaxMeleeProbes').
//
// A melee probe set (class Unk_14c43f0, vtable 0x14c4400, 0x2ca0 bytes; layout in
// unk/game-player.h): vf_10 (0x5a9bf0) walks the NPCs (and, in network games, the other players)
// that are enemies of the given object and within the given distance, and for each of them kicks
// two sphere-cast jobs (AddProbe): one from the object towards the target and one back.  A probe
// (Probe::Init, 0x5aa670) opens 14 sphere probes: 0..2 along the line between the two objects
// (sub_05ab530), 3..4 in front of the target (sub_05aab50), 5..6 / 11..12 (sub_05aad60),
// 7..10 to the sides (sub_05ab770) and 13 along the source's
// up axis (sub_05ab380).  vf_18 gathers the results, vf_20 / vf_28 hand them out.  Roles [I].
//
// Names with evidence: AddProbe (__FUNCTION__ string), m_numProbes and kMaxMeleeProbes (assert
// text).  Everything else keeps placeholders.
#include <stddef.h>
#include "unk/startup.h"
#include "unk/level.h"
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
    const Locator targetLoc = pTarget->m_boundFrame.GetLocatorWs();
    Unk_Vec4 targetPos = targetLoc.m_pos;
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
    // Q14: swapped-pair add order of the dot product.
    __m128 n = UnkV_NormalizeOr(flat, UnkV_Dot3P(flat, flat), dir.m);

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

// Navigation helpers. The query fills eight packed handles followed by a count.
// [I] The second argument at 0x5a94b0 is the oriented box built in TU 589.
bool sub_0c6d9b0(const Unk_Aabb&, const Unk_Vec4&, const Unk_Vec4&);

// @func 0x005a89b0
uint32_t sub_05a89b0(const Unk_Vec4& pos, NavPolyHandle* out, uint32_t limit, float radius)
{
    Unk_FindNavMeshParams find = {};
    find.m_pos = pos;
    find.m_radius = 0.6f;
    find.m_yThreshold = 2.0f;
    sub_089a6e0(g_1520860, &find);
    if (!find.m_pMesh)
        return 0;

    Unk_Vec4* points = (Unk_Vec4*)__builtin_alloca(limit * sizeof(Unk_Vec4));
    Unk_NavMeshHandle mesh;
    sub_08990b0(&mesh, find.m_pMesh);
    Unk_ReachablePolysParams params = {};
    params.field_00 = pos;
    params.m_radius = params.field_18 = radius;
    params.m_yThreshold = 0.6f;
    params.field_20[0] = mesh.m_id;
    params.field_34 = 0xffffffff;
    params.field_3c = 1;
    params.field_44 = 0xffbbbbbb;
    return sub_088dd00(out, points, limit, &params);
}

// @func 0x005a8af0
bool sub_05a8af0(const Locator& loc)
{
    Unk_NavId ids[16] = {};
    NavPolyHandle* handles = reinterpret_cast<NavPolyHandle*>(ids);
    uint32_t count = sub_05a89b0(loc.m_pos, handles, 16, 1.0f);
    if (!count)
        return true;
    Unk_NavMesh* mesh = sub_08991b0(handles);
    Unk_Vec4 points[6];
    for (int i = 0; i < 6; ++i) {
        float x = i % 3 == 0 ? 0.0f : i % 3 == 1 ? 0.25f : -0.25f;
        __m128 offset = _mm_setr_ps(x, 0, i < 3 ? -0.15f : 0.15f, 0);
        __m128 world = loc.m_pos.m + UnkQ_Rotate(loc.m_rot.m, offset);
        points[i] = UnkQ_InvRotate(mesh->m_locator.m_rot.m, world - mesh->m_locator.m_pos.m) - mesh->m_50.m;
    }
    bool covered[6] = {};
    for (uint32_t n = 0; n < count; ++n) {
        Unk_NavPoly* poly = sub_08991d0(handles + n);
        for (int j = 0; j < 6; ++j)
            covered[j] = covered[j] || sub_089bef0(poly, points[j]);
    }
    // All six tests run but only the first three enter the ANDs at 0x5a936b.
    return covered[0] && covered[1] && covered[2];
}

// @func 0x005a9380
uint32_t sub_05a9380(void* query, const Unk_Vec4& pos, float radius)
{
    UNK_AT(uint32_t, query, 0x40) = 0;
    return UNK_AT(uint32_t, query, 0x40) = sub_05a89b0(pos, (NavPolyHandle*)query, 8, radius);
}

static inline __m128 Unk_MeleeVertex(const Unk_NavPoly* p, unsigned i)
{
    Unk_NavMeshHandle handle = {p->m_meshId};
    Unk_NavMesh* mesh = sub_08990d0(&handle);
    const float* v = p->m_verts[i];
    __m128 local = _mm_setr_ps(v[0], v[1], v[2], v[1]) + mesh->m_50.m;
    return UnkQ_Rotate(mesh->m_locator.m_rot.m, local) + mesh->m_locator.m_pos.m;
}

// @func 0x005a94b0
bool sub_05a94b0(void* query, const void* test)
{
    const Locator& loc = *(const Locator*)test;
    bool clear = true;
    for (uint32_t n = 0; n < UNK_AT(uint32_t, query, 0x40); ++n) {
        Unk_NavPoly* p = sub_08991d0((NavPolyHandle*)query + n);
        if (!p)
            continue;
        for (unsigned i = 0; i < p->m_numAdjacent; ++i) {
            if (p->m_adjacent[i] != 0xffffffff)
                continue;
            __m128 a = Unk_MeleeVertex(p, i);
            __m128 b = Unk_MeleeVertex(p, (i + 1) & 3);
            if (sub_0c6d9b0(UNK_AT(Unk_Aabb, test, 0x20),
                            UnkQ_InvRotate(loc.m_rot.m, a - loc.m_pos.m),
                            UnkQ_InvRotate(loc.m_rot.m, b - loc.m_pos.m))) {
                clear = false;
                break;
            }
        }
    }
    return clear;
}

static inline __m128 Unk_MeleeAim(__m128 direction, __m128 start,
                                 Unk_MeleeProbeTarget* targets, uint32_t count)
{
    const __m128 forward = _mm_setr_ps(0, 0, 1, 0);
    __m128 axis = UnkV_NormalizeOr(direction, UnkV_Dot3(direction, direction), forward);
    __m128 result = axis;
    float best = __FLT_MAX__;
    for (uint32_t i = 0; i < count; ++i) {
        if (targets[i].field_98[0x18] > 1)
            continue;
        BoundFrame& frame = targets[i].m_frame;
        __m128 offset = frame.GetLocatorWs().m_pos.m - start;
        float distance = __builtin_sqrtf(offset[0] * offset[0] + offset[2] * offset[2]);
        __m128 facing = UnkQ_Rotate(frame.GetLocatorWs().m_rot.m, forward);
        __m128 to = (frame.GetLocatorWs().m_pos.m - start) * _mm_setr_ps(1, 0, 1, 0);
        if (!(distance <= 1.2f && UnkV_Dot3(axis, facing)[0] >= 0.707f))
            continue;
        to = UnkV_NormalizeOr(to, UnkV_Dot3(to, to), _mm_setzero_ps());
        float dot = UnkV_Dot3(axis, to)[0];
        float score = distance * 10.0f + dot;
        if (dot >= 0.707f && score < best) {
            best = score;
            result = to;
        }
    }
    return result;
}

static inline void Unk_MeleeCastPair(Unk_CastJob* job, int upper, int lower,
                                     Unk_Vec4 start, Unk_Vec4 end)
{
    Unk_ProbeFilter28 filter = {};
    filter.m_layers = 0x10001a;
    sub_0937240(job, upper, &start, &end);
    sub_09375a0(job, upper, &filter);
    sub_09372b0(job, upper, 0.2f);
    __m128 drop = _mm_setr_ps(0, 0.4f, 0, 0.4f);
    start = start.m - drop;
    end = end.m - drop;
    sub_0937240(job, lower, &start, &end);
    sub_09375a0(job, lower, &filter);
    sub_09372b0(job, lower, 0.2f);
}

// @func 0x005aad60
void Unk_14c43f0::Probe::sub_05aad60(const Unk_Vec4& pos, Unk_Vec4 targetPos,
                                     Unk_MeleeProbeTarget* pTargets, uint32_t numTargets)
{
    __m128 start = targetPos.m + _mm_setr_ps(0, 1.4f, 0, 1.4f);
    __m128 aim = Unk_MeleeAim(targetPos.m - pos.m, start, pTargets, numTargets);
    NdGameObject* object = (NdGameObject*)Unk_ProcessFromHandle(m_hTarget.m_pRec, m_hTarget.m_id);
    __m128 forward = UnkQ_Rotate(object->m_boundFrame.GetLocatorWs().m_rot.m, _mm_setr_ps(0, 0, 1, 0));
    Unk_MeleeCastPair((Unk_CastJob*)m_job.m_job, 5, 6, start, start + aim * _mm_set1_ps(4));
    Unk_MeleeCastPair((Unk_CastJob*)m_job.m_job, 11, 12, start, start - forward * _mm_set1_ps(4));
}

// @func 0x005ab770
void Unk_14c43f0::Probe::sub_05ab770(const Unk_Vec4& pos, Unk_Vec4 dir, int32_t i0, int32_t i1,
                                     Unk_MeleeProbeTarget* pTargets, uint32_t numTargets)
{
    __m128 start = pos.m + _mm_setr_ps(0, 1.4f, 0, 1.4f);
    __m128 aim = Unk_MeleeAim(dir.m, start, pTargets, numTargets);
    Unk_MeleeCastPair((Unk_CastJob*)m_job.m_job, i0, i1, start, start + aim * _mm_set1_ps(4));
}

static inline BoundFrame& Unk_MeleeFrame(Unk_MeleeProbeResult& r, int index)
{
    return UNK_AT(BoundFrame, &r, 0x20 + index * 0x60);
}

static inline uint16_t& Unk_MeleeFlags(Unk_MeleeProbeResult& r)
{
    return UNK_AT(uint16_t, &r, 0x390);
}

static inline Process* Unk_MeleeObject(Unk_ProbeHitObject hit)
{
    return Unk_ProcessFromHandle((Unk_ProcessHandleRec*)hit.m_rec, hit.m_pid);
}

// @func 0x005ac5a0 sym=_Z11sub_05ac5a0PN11Unk_14c43f05ProbeEiiPbS2_P10BoundFrameP15Unk_MeleeHandleP8Unk_Vec4PmPfSA_
void sub_05ac5a0(Unk_14c43f0::Probe* probe, int top, int bottom, bool* low, bool* high,
                 BoundFrame* frame, Unk_MeleeHandle* handle, Unk_Vec4* normal,
                 uint64_t* surface, float* angle, float* distance)
{
    const __m128 forward = _mm_setr_ps(0, 0, 1, 0);
    *low = *high = false;
    *normal = forward;
    *angle = 0;
    *distance = -1;
    Unk_CastJob* job = (Unk_CastJob*)probe->m_job.m_job;
    if (!sub_0937210(job))
        return;
    ((ICollCastJob*)job)->sub_0927f80();
    bool upper = sub_09377f0(job, top) != 0;
    bool lower = sub_09377f0(job, bottom) != 0;
    if (!upper && !lower)
        return;

    int selected = upper ? top : bottom;
    Unk_Vec4 a = upper ? sub_0937970(job, top, 0) : Unk_Vec4(_mm_set1_ps(-1));
    Unk_Vec4 b = lower ? sub_0937970(job, bottom, 0) : Unk_Vec4(_mm_set1_ps(-1));
    if (upper && lower && _mm_movemask_ps(_mm_cmplt_ps(b.m, a.m)) == 15) {
        Unk_Vec4 p = sub_0937a60(job, top, 0);
        __m128 delta = p.m - sub_0937a60(job, bottom, 0).m;
        upper = UnkV_SafeSqrt(_mm_set1_ps(delta[0] * delta[0] + delta[2] * delta[2]))[0] <= 0.25f;
        selected = bottom;
    }
    if (!sub_05ec6e0(Unk_MeleeObject(sub_0937b40(job, selected, 0))))
        return;
    if ((sub_0937810(job, top, 0) && (sub_0937ba0(job, top, 0) & 0x1000000)) ||
        (sub_0937810(job, bottom, 0) && (sub_0937ba0(job, bottom, 0) & 0x1000000)))
        return;

    *normal = sub_0937ab0(job, selected, 0);
    Unk_Vec4 up = _mm_setr_ps(0, 1, 0, 0);
    StringId32 id = UNK_AT(StringId32, g_1524a70.field_00, 0x3200);
    if (id) {
        if (EntitySpawner* spawner = sub_07a0730(g_1524a70.field_48, id))
            up = UnkQ_Rotate(sub_0796fb0(spawner).GetLocatorWs().m_rot.m, up.m);
    }
    __m128 slope = UnkV_Dot3(up.m, normal->m);
    if (slope[0] > 0.7f || (sub_0937ba0(job, selected, 0) & 0x1000))
        return;
    // The splatted dot is subtracted directly at 0x5ac9bc.
    __m128 flat = normal->m - slope;
    *normal = flat * UnkV_RsqrtNR(UnkV_Dot3(flat, flat));
    float dot = UnkV_Dot3(_mm_setzero_ps() - normal->m, sub_0937730(job, selected).m)[0];
    if (dot < 0.5f)
        return;
    *angle = __builtin_acosf(dot > 1 ? 1 : dot) * 57.29578f;
    Unk_Vec4 point = sub_0937a60(job, selected, 0);
    point = point.m + sub_0937c30(job, selected, 0).m;
    const Unk_MeleeHandle& target = probe->m_hTarget;
    auto targetPosition = [&]() {
        auto* obj = (NdGameObject*)Unk_ProcessFromHandle(target.m_pRec, target.m_id);
        return obj->m_boundFrame.GetLocatorWs().m_pos.m;
    };
    point = point.m + up.m * UnkV_Dot3(targetPosition() - point.m, up.m);
    if (UnkV_Dot3(probe->m_pos.m - point.m, up.m)[0] > 0.5f)
        return;
    __m128 to = (targetPosition() - probe->m_pos.m) * _mm_setr_ps(1, 0, 1, 0);
    __m128 facing = _mm_setzero_ps() - UnkV_NormalizeOr(to, UnkV_Dot3(to, to), forward);
    float cosine = UnkV_Dot3(facing, normal->m)[0];
    float theta = __builtin_acosf(cosine < -1 ? -1 : cosine > 1 ? 1 : cosine);
    if (theta * 57.29578f > 0) {
        // [V] Interpolation is present even with the zero angular limit at 0x5acda0.
        float t = 0.0f / (theta * 57.29578f);
        float denom = sinf(theta);
        facing = facing * _mm_set1_ps(sinf(theta * t) / denom) +
                 normal->m * _mm_set1_ps(sinf(theta * (1 - t)) / denom);
        facing = UnkV_NormalizeOr(facing, UnkV_Dot3(facing, facing), normal->m);
    }
    __m128 delta = point.m - sub_09376d0(job, selected).m;
    *distance = UnkV_SafeSqrt(_mm_set1_ps(delta[0] * delta[0] + delta[2] * delta[2]))[0];
    frame->sub_0a7c000(point);
    facing -= up.m * UnkV_Dot3(facing, up.m);
    frame->sub_0a7c0a0(sub_0c6e230(UnkV_NormalizeOr(facing, UnkV_Dot3(facing, facing), forward), up, true));
    frame->sub_0a7c150(GetPlayer(0)->sub_07cdf80());

    Unk_ProbeHitObject hit = sub_0937b40(job, selected, 0);
    if (RigidBody* body = UNK_AT(RigidBody*, &hit, 0x10)) {
        Locator old = sub_090b170(body);
        Locator loc = frame->GetLocatorWs();
        Locator now = sub_090b000(body);
        __m128 local = UnkQ_InvRotate(old.m_rot.m, loc.m_pos.m - old.m_pos.m);
        loc.m_pos = now.m_pos.m + UnkQ_Rotate(now.m_rot.m, local);
        loc.m_rot = UnkQ_Mul(now.m_rot.m, UnkQ_Mul(UnkQ_Conj(old.m_rot.m), loc.m_rot.m));
        frame->SetLocatorWs(loc);
    }
    *high = upper;
    *low = !upper;
    Process* process = Unk_MeleeObject(sub_0937b40(job, upper ? top : bottom, 0));
    handle->m_pRec = process ? UNK_AT(Unk_ProcessHandleRec*, process, 0x78) : NULL;
    handle->m_id = process ? UNK_AT(uint32_t, process, 0x8c) : 0;
    *surface = sub_0937ba0(job, selected, 0);
}

// @func 0x005ac130
Unk_MeleeProbeResult Unk_14c43f0::Probe::sub_05ac130(uint32_t, uint32_t)
{
    Unk_MeleeProbeResult result;
    result.field_10 = m_hTarget;
    Unk_CastJob* job = (Unk_CastJob*)m_job.m_job;
    bool clear = false;
    if (sub_0937210(job)) {
        ((ICollCastJob*)job)->sub_0927f80();
        clear = !sub_09377f0(job, 3) && !sub_09377f0(job, 4);
    }
    uint16_t& flags = Unk_MeleeFlags(result);
    flags = (flags & ~2) | (clear ? 2 : 0);
    result.field_00 = m_pos;
    int index = -1;
    if (sub_0937210(job) && m_hTarget.m_pRec && m_hTarget.m_id) {
        Process* p = UNK_AT(Process*, m_hTarget.m_pRec, 8);
        if (p && UNK_AT(uint32_t, p, 0x8c) == m_hTarget.m_id) {
            ((ICollCastJob*)job)->sub_0927f80();
            for (int i = 0; i < 3; ++i) {
                if (!sub_09377f0(job, i)) {
                    index = i;
                    if (index)
                        result.field_00 = sub_09376d0(job, i).m - _mm_setr_ps(0, 1, 0, 0);
                    break;
                }
            }
        }
    }
    flags = (flags & 0xfc02) | (index != 0);
    if (index != 0)
        return result;
    bool low[4], high[4];
    for (int i = 0; i < 4; ++i)
        sub_05ac5a0(this, 5 + i * 2, 6 + i * 2, &low[i], &high[i], &Unk_MeleeFrame(result, i),
                    &UNK_AT(Unk_MeleeHandle, &result, 0x200 + i * 16), &result.field_1a0[i],
                    &UNK_AT(uint64_t, &result, 0x360 + i * 8), &UNK_AT(float, &result, 0x1e0 + i * 4),
                    &UNK_AT(float, &result, 0x1f0 + i * 4));
    for (int i = 0; i < 4; ++i) {
        auto* target = (NdGameObject*)Unk_ProcessFromHandle(m_hTarget.m_pRec, m_hTarget.m_id);
        Unk_MeleeFrame(result, i).sub_0a7c150(target->m_boundFrame);
        flags |= (low[i] | high[i] << 1) << (2 + 2 * i);
    }
    return result;
}

// @func 0x005ad3c0
void sub_05ad3c0(Unk_14c43f0::Result* result, BoundFrame* frame, int* count)
{
    __m128 axis = UnkQ_Rotate(frame->GetLocatorWs().m_rot.m, _mm_setr_ps(0, 0, 1, 0));
    __m128 side = UnkQ_Rotate(frame->GetLocatorWs().m_rot.m, _mm_setr_ps(1, 0, 0, 0));
    Locator loc = frame->GetLocatorWs();
    __m128 pos = loc.m_pos.m + UnkQ_Rotate(loc.m_rot.m, _mm_setr_ps(-0.4f, 1.5f, 0, 1.5f));
    Unk_CastJob* job = (Unk_CastJob*)result->m_job.m_job;
    const float shifts[3] = {0, 0.25f, -0.25f};
    for (float shift : shifts) {
        __m128 offset = side * _mm_set1_ps(shift);
        Unk_Vec4 from = pos - axis * _mm_set1_ps(0.2f) + offset;
        Unk_Vec4 to = pos + offset + axis * _mm_set1_ps(0.1f);
        sub_0937240(job, *count, &from, &to);
        sub_09372b0(job, *count, 0.15f);
        ++*count;
    }
}

static const int Unk_MeleeOrder[] = {0, 3, 1, 2};

// @func 0x005abbd0
void Unk_14c43f0::Result::sub_05abbd0()
{
    Unk_CastJob* job = (Unk_CastJob*)m_job.m_job;
    if (sub_0937210(job))
        sub_0937230(job);
    sub_0936fc0(job, 7, 1, 0x1000, 7, NULL, 0);
    int count = 0;
    for (int i : Unk_MeleeOrder) {
        if (!(Unk_MeleeFlags(m_result) & (12 << (2 * i))))
            continue;
        Locator loc = Unk_MeleeFrame(m_result, i).GetLocatorWs();
        Unk_Vec4 start = loc.m_pos.m + UnkQ_Rotate(loc.m_rot.m, _mm_setr_ps(0, 1, -0.75f, 1));
        Unk_Vec4 end = start.m - UnkQ_Rotate(loc.m_rot.m, _mm_setr_ps(0, 1, 0, 0)) * _mm_set1_ps(2);
        sub_0937240(job, count, &start, &end);
        sub_09372b0(job, count++, 0.5f);
    }
    if (Unk_MeleeFlags(m_result) & 8)
        sub_05ad3c0(this, &m_result.field_20, &count);
    if (count) {
        Unk_ProbeFilter28 filter = {};
        filter.m_layers = 0x10001a;
        sub_09374a0(job, &filter);
        sub_09370e0(job, "", 0, "", count);
    }
}

// @func 0x005ad690
void Unk_14c43f0::Result::sub_05ad690(Unk_MeleeProbeResult* pOut, bool flag)
{
    uint16_t& flags = Unk_MeleeFlags(m_result);
    flags &= ~0x1c00;
    Unk_CastJob* job = (Unk_CastJob*)m_job.m_job;
    if (sub_0937210(job)) {
        ((ICollCastJob*)job)->sub_0927f80();
        bool hadUpper = flags & 8;
        float oldHeight = m_result.field_20.GetLocatorWs().m_pos.m[1];
        int count = 0;
        for (int i : Unk_MeleeOrder) {
            unsigned mask = 12 << (2 * i);
            if (!(flags & mask))
                continue;
            BoundFrame& frame = Unk_MeleeFrame(m_result, i);
            int index = count++;
            if (sub_0937810(job, index, 0)) {
                Locator loc = frame.GetLocatorWs();
                __m128 delta = sub_0937a60(job, index, 0).m - loc.m_pos.m;
                float dy = UnkQ_InvRotate(loc.m_rot.m, delta)[1] - 0.5f;
                if (__builtin_fabsf(dy) < 0.25f) {
                    frame.sub_0a7c000(loc.m_pos.m + UnkQ_Rotate(loc.m_rot.m, _mm_setr_ps(0, dy, 0, dy)));
                    continue;
                }
            }
            flags &= ~mask;
        }
        if (hadUpper) {
            float height = m_result.field_20.GetLocatorWs().m_pos.m[1];
            if ((flags & 8) && __builtin_fabsf(height - oldHeight) < 0.2f) {
                bool center = sub_0937810(job, count, 0);
                bool right = sub_0937810(job, count + 1, 0);
                bool left = sub_0937810(job, count + 2, 0);
                if (!center) {
                    Unk_Vec4 a = _mm_setr_ps(1, 0, 0, 0.33f);
                    Unk_Vec4 b = _mm_setr_ps(0.5f, 0.5f, 0.5f, 0.33f);
                    sub_0938050(job, 1, -1, 0x7fffffff, &a, &b);
                }
                flags = (flags & ~0x1c00) | center << 10 | left << 11 | right << 12;
            }
        }
    }
    if (!flag) {
        for (int i = 0; i < 4; ++i) {
            if (flags & (12 << (2 * i)))
                sub_05a9380((U8*)&m_result + 0x240 + i * 0x48, Unk_MeleeFrame(m_result, i).GetLocatorWs().m_pos, 4.0f);
        }
    }
    if (flags & 8)
        m_result.field_20.GetLocatorWs();
    *pOut = m_result;
}
