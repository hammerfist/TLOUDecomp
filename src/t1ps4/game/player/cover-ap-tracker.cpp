// t1ps4/src/game/player/cover-ap-tracker.cpp (TU 457, 0x439cf0..0x43d979, 29 functions).
// Path: assert file string 'c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/cover-ap-tracker.cpp'
// (0x43a8a0, 0x43c5e0); the inline collector code carries '.\game/player/cover-ap-tracker.h'
// (AddCover, 0x43d7c0).
// Reconstruction by o55-gply-7.
//
// What it is (roles [I] from the code): a cover tracker (Unk_CoverApTracker, unk/game-cover.h)
// embedded in the Npc and in the player's cover code.
//   * A ring of 40 rays (length 3) around a locator is kicked on the tracker's ray job (0x43a600).
//     The next update (0x43a7e0) reads the hits (0x43a8a0: XZ normal, no floor-like normals,
//     surface bit 28 dropped) and hands them to two collectors: the base one stores every cover
//     in m_list900, the second one (file-local, vtable 0x14b4b48) only hits within 0.781 (XZ) of
//     the update position in m_list910.
//   * Hits are chained into covers (0x43cfb0, 0x43c7b0: neighbouring rays with parallel normals,
//     coplanar within 0.1 and closer than 1.0), the chain is fitted with a 2D principal axis
//     (0x439cf0) and turned into a cover record (0x43cb00, Unk_CoverApRef 0x43d420).
//   * 0x43af70 gathers the cover action packs of friendly NPCs within 5 m of the player into
//     m_list920 (0x43ac80).
//   * Searches: nearest cover within reach (0x439ff0 used by 0x43b3c0 / 0x43b980), a jump search
//     (0x43b470, no callers), the cover matching a given one (0x43ba60, 0x43bc60) and the merge of
//     two matching covers (0x43d560).
//   * A 7-sphere probe set around a locator (0x43bff0) and its four result flags (0x43c5e0).
//
// Names: AddCover [N assert function name]; everything else is a placeholder.  Several member
// functions do not read the tracker (their callers leave rdi undefined): they are kept as
// members because the image passes the remaining arguments from rsi on.
#include <stddef.h>
#include <stdint.h>
#include <math.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"   // BoundFrame, Locator, Unk_Binding, UnkQ_Rotate
#include "unk/process.h"       // Process, ProcessSnapshot, Unk_ProcessFromHandle, sub_0a73a90
#include "unk/game-object.h"   // Character, NdGameObjectSnapshot, g_1645f10, cast-job helpers
#include "unk/ndphys.h"        // Unk_CastJob, Unk_CastProbe90, Unk_ProbeFilter28, job entries
#include "unk/feature.h"       // Unk_FeatureSeg, Unk_SegSegResult, sub_08dc430
#include "unk/nav.h"           // Unk_ActionPack, Unk_CoverActionPack, sub_08a8880, sub_0898be0
#include "unk/ai-controller.h" // Unk_NavCharacter, sub_08688a0
#include "unk/game-ai.h"       // Unk_NpcManagerAccess, sub_00c9250, sub_00c81a0/c0, GetApReferenceForCover
#include "unk/game-net.h"      // sub_04d6c80
#include "unk/player-jumps.h"  // sub_059bc50
#include "unk/game-player.h"   // Unk_CoverApRef, sub_043bc60, sub_043d560, sub_04a4c20
#include "unk/game-cover.h"    // Unk_CoverApTracker, Unk_CoverApCollector, Unk_CoverList

#define COVER_AP_TRACKER_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/cover-ap-tracker.cpp"
#define COVER_AP_TRACKER_H    ".\\game/player/cover-ap-tracker.h"

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))
#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

static const uint32_t kNumRayProbes    = 40;   // [N 'kNumProbes'] [V 0x43aa19, loop bounds]
static const uint32_t kNumSphereProbes = 7;    // [N 'kNumProbes'] [V 0x43c668]

// Data byte, initialised to 1, read only by 0x43b3c0 [V].  Role UNRESOLVED (an enable switch [I]).
bool g_15200e0 = true;

// ---------------------------------------------------------------------------
// File-local types and helpers.
// ---------------------------------------------------------------------------

// Bit set of the visited ray hits (one 64-bit word; indexed by word and bit [V 0x43c84f..0x43c866]).
struct Unk_CoverApBits
{
    uint64_t m_words[1];

    bool IsBitSet(uint64_t i) const { return (m_words[i >> 6] >> (i & 63)) & 1; }
    void SetBit(uint64_t i) { m_words[i >> 6] |= 1ull << (i & 63); }
};

// Principal axes of a point set in the XZ plane (sret, 0x50 bytes) [V 0x439cf0].
struct Unk_CoverApFit
{
    Unk_Vec4 m_axis0;   // +0x00 eigenvector of the larger eigenvalue, normalised
    Unk_Vec4 m_axis1;   // +0x10 eigenvector of the smaller eigenvalue, normalised
    Unk_Vec4 m_eig0;    // +0x20 larger eigenvalue (splat)
    Unk_Vec4 m_eig1;    // +0x30 smaller eigenvalue (splat)
    Unk_Vec4 m_mean;    // +0x40 mean point
};

// Collector of the covers near a position (vtable 0x14b4b48: slots 0x43d8f0, 0x43d970, then the
// base's AddCover and vf_18).  Constructed only by 0x43a7e0.
class Unk_CoverApNearCollector : public Unk_CoverApCollector
{
public:
    Unk_CoverApNearCollector(Unk_CoverList<Unk_CoverApRef>* pList, const Unk_Vec4& pos)
        : Unk_CoverApCollector(pList), m_pos(pos) {}

    virtual bool  vf_00(const Unk_CoverApProbeHit* pHit);   // 0x43d8f0
    virtual float vf_08();                                  // 0x43d970

    Unk_Vec4 m_pos;   // +0x10 [V]
};

template <class T>
static inline void Unk_RelocPtr(T*& p, int64_t delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)p;
    if (q < (char*)hi && q >= (char*)lo && q)
        p = (T*)(q + delta);
}

// The ray job member's constructor (0x935bc0), run before the other members [V 0x43a349].
inline Unk_CoverApRayJob::Unk_CoverApRayJob()
{
    sub_0935bc0(Get());
}

// The job finished and its results can be read: IsValid and bit 5 of byte +0x46.  INFERRED helper
// (inlined twice in each reader [V 0x43a8c2..0x43a8f4, 0x43c5f4..0x43c633]); the byte lies in the
// part of Unk_CastJob that ndphys.h does not declare.
static inline bool Unk_RayJobReady(Unk_CastJob* pJob)
{
    return sub_0935fa0(pJob) && (((const uint8_t*)pJob)[0x46] & 0x20);
}
static inline bool Unk_SphereJobReady(Unk_CastJob* pJob)
{
    return sub_0937210(pJob) && (((const uint8_t*)pJob)[0x46] & 0x20);
}

static inline __m128 Unk_Sign(__m128 v)   // 1 for v >= 0, -1 for v < 0, 0 for NaN [V 0x43be17]
{
    return _mm_or_ps(_mm_and_ps(_mm_cmplt_ps(v, _mm_setzero_ps()), _mm_set1_ps(-1.0f)),
                     _mm_and_ps(_mm_cmple_ps(_mm_setzero_ps(), v), _mm_set1_ps(1.0f)));
}

// Distance in the XZ plane (sqrt(x*x + z*z) of the difference).
static inline __m128 Unk_DistXZ(__m128 a, __m128 b)
{
    __m128 d = _mm_sub_ps(a, b);
    d = _mm_mul_ps(d, d);
    return UnkV_SafeSqrt(_mm_add_ps(UnkV_Splat0(d), UnkV_Splat2(d)));
}

// Local +Z axis of a rotation quaternion (as player-flame.cpp's helper).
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

// Three-float vector constructor of the original vector class: w repeats y [V 0x43c253..0x43c264].
static inline __m128 Unk_MakeVec3(float x, float y, float z)
{
    return _mm_setr_ps(x, y, z, y);
}

static inline Unk_Vec3 Unk_ToVec3(__m128 v)
{
    Unk_Vec3 r;
    r.x = _mm_cvtss_f32(v);
    r.y = _mm_cvtss_f32(UnkV_Splat1(v));
    r.z = _mm_cvtss_f32(UnkV_Splat2(v));
    return r;
}

static inline __m128 Unk_ClearY(__m128 v)
{
    return _mm_blend_ps(v, _mm_setzero_ps(), 2);
}

// Element i of a list, index unsigned (zero-extended [V 0x43c874]).
template <class T>
static inline T* Unk_ListAt(const Unk_CoverList<T>* pList, uint32_t i)
{
    return &pList->m_pData[i];
}

static inline int Unk_WrapIndex(int i, int n)
{
    while (i < 0)
        i += n;
    return i % n;
}

static inline void Unk_InitProbe(Unk_CastProbe90* p)
{
    p->m_start.m = _mm_setzero_ps();
    p->m_dir.m = _mm_setzero_ps();
    p->m_radius = 0.0f;
    p->field_30 = -1.0f;
    p->field_40.m = _mm_setzero_ps();
    p->field_50.m = _mm_setzero_ps();
    p->field_60.m = _mm_setzero_ps();
    p->field_70.m = _mm_setzero_ps();
    p->field_80 = 0;
}

// ---------------------------------------------------------------------------
// Functions, in address order.
// ---------------------------------------------------------------------------

// @func 0x00439cf0
// No callers (inlined into 0x43cb00).  Mean of the points and the eigen decomposition of their
// XZ covariance [[a, b], [b, c]]: eigenvector (l - c, 0, b) when |b| > 1e-4, else the X / Z axes.
// With no points the mean is NaN (0 * 1/0), as compiled.
Unk_CoverApFit sub_0439cf0(const Unk_CoverList<const Unk_CoverApProbeHit*>* pPoints)
{
    uint32_t n = pPoints->m_size;
    __m128 sum = _mm_setzero_ps();
    for (uint32_t i = 0; i < n; i++)
        sum = _mm_add_ps(sum, pPoints->m_pData[i]->m_point.m);
    __m128 inv = _mm_set1_ps(1.0f / (float)n);
    __m128 mean = _mm_mul_ps(sum, inv);

    float xx = 0.0f, xz = 0.0f, zz = 0.0f;
    for (uint32_t i = 0; i < n; i++) {
        __m128 d = _mm_sub_ps(pPoints->m_pData[i]->m_point.m, mean);
        __m128 sq = _mm_mul_ps(d, d);
        xx += _mm_cvtss_f32(sq);
        xz += _mm_cvtss_f32(_mm_mul_ps(UnkV_Splat0(d), UnkV_Splat2(d)));
        zz += _mm_cvtss_f32(UnkV_Splat2(sq));
    }
    float invf = _mm_cvtss_f32(inv);
    __m128 a = _mm_set1_ps(xx * invf);
    __m128 b01 = _mm_set1_ps(xz * invf);
    __m128 b10 = _mm_set1_ps(xz * invf);
    __m128 c = _mm_set1_ps(zz * invf);

    __m128 tr = _mm_add_ps(c, a);
    __m128 det = _mm_sub_ps(_mm_mul_ps(c, a), _mm_mul_ps(b10, b01));
    __m128 s = UnkV_SafeSqrt(_mm_sub_ps(_mm_mul_ps(_mm_mul_ps(tr, tr), UnkV_RecipNR(_mm_set1_ps(4.0f))), det));
    __m128 half = _mm_mul_ps(tr, UnkV_RecipNR(_mm_set1_ps(2.0f)));
    __m128 l0 = _mm_add_ps(half, s);
    __m128 l1 = _mm_sub_ps(half, s);

    __m128 v0, v1;
    if (UnkV_AllTrue(_mm_cmplt_ps(_mm_set1_ps(1e-4f), UnkV_Abs(b10)))) {
        v0 = _mm_unpackhi_ps(_mm_unpackhi_ps(_mm_sub_ps(l0, c), b10), _mm_setzero_ps());
        v1 = _mm_unpackhi_ps(_mm_unpackhi_ps(_mm_sub_ps(l1, c), b10), _mm_setzero_ps());
    } else if (UnkV_AllTrue(_mm_cmplt_ps(UnkV_Abs(a), UnkV_Abs(c)))) {
        v0 = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
        v1 = _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f);
    } else {
        v0 = _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f);
        v1 = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
    }

    Unk_CoverApFit fit;
    fit.m_axis0.m = UnkV_NormalizeOr(v0, UnkV_Dot3(v0, v0), v0);
    fit.m_axis1.m = UnkV_NormalizeOr(v1, UnkV_Dot3(v1, v1), v1);
    fit.m_eig0.m = l0;
    fit.m_eig1.m = l1;
    fit.m_mean.m = mean;
    return fit;
}

// @func 0x00439ff0
// Nearest cover of pList to *pPos in the XZ plane within sub_04a4c20(player) * f, facing pDir
// (normal . dir >= 0.5) when given and within *pMaxPlaneDist of the cover plane when given.
// Found: *ppFound = the record, pFrame placed at its +0x20 point facing away from its normal and
// unbound.  Callers 0x43b3c0, 0x43b980.
bool Unk_CoverApTracker::sub_0439ff0(const Unk_CoverList<Unk_CoverApRef>* pList, Character* pPlayer,
                                     const Unk_Vec4* pPos, const Unk_Vec4* pDir, const float* pMaxPlaneDist,
                                     float f, BoundFrame* pFrame, const Unk_CoverApRef** ppFound)
{
    float scale = sub_04a4c20(pPlayer);
    *ppFound = NULL;
    if (pList->m_size == 0)
        return false;

    __m128 maxDist = _mm_set1_ps(scale * f);
    __m128 pos = pPos->m;
    __m128 best = _mm_set1_ps(3.40282347e+38f);
    int bestIndex = -1;
    for (uint32_t i = 0; i < pList->m_size; i++) {
        const Unk_CoverApRef* pCover = &pList->m_pData[i];
        if (pDir != NULL &&
            UnkV_AllTrue(_mm_cmplt_ps(UnkV_Dot3(pCover->field_30.m, pDir->m), _mm_set1_ps(0.5f))))
            continue;
        if (pMaxPlaneDist != NULL &&
            fabsf(_mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(_mm_sub_ps(pos, pCover->field_20.m), pCover->field_30.m)))) >
                *pMaxPlaneDist)
            continue;
        __m128 dist = Unk_DistXZ(pos, pCover->field_20.m);
        if (!UnkV_AllTrue(_mm_cmple_ps(dist, maxDist)))
            continue;
        if (UnkV_AllTrue(_mm_cmplt_ps(dist, best))) {
            best = dist;
            bestIndex = (int)i;
        }
    }
    if (bestIndex < 0)
        return false;

    const Unk_CoverApRef* pCover = &pList->m_pData[(uint32_t)bestIndex];
    *ppFound = pCover;
    __m128 point = pCover->field_20.m;
    Unk_Vec4 back(_mm_sub_ps(_mm_setzero_ps(), pCover->field_30.m));
    Unk_Vec4 rot = sub_0c6e0b0(back);
    pFrame->SetLocatorWs(Locator(point, rot.m));
    pFrame->sub_0a7c150(Unk_Binding());
    return true;
}

// @func 0x0043a340
// Callers Npc::Npc (0x95c20) and 0x500180.  The 26 record constructors only clear the handles.
Unk_CoverApTracker::Unk_CoverApTracker()
    : field_d0(false)
{
    m_list900.m_size = 0;
    m_list900.m_allocSize = 16;
    m_list900.m_pData = m_buf900;
    m_list910.m_size = 0;
    m_list910.m_allocSize = 8;
    m_list910.m_pData = m_buf910;
    m_list920.m_size = 0;
    m_list920.m_allocSize = 2;
    m_list920.m_pData = m_buf920;
    field_930 = false;
}

// @func 0x0043a5f0
// Tail call (the ray job is the tracker's first member).  Callers 0xb6100, 0x503270, 0x504d80.
void Unk_CoverApTracker::sub_043a5f0(const Locator* pLoc, float arc)
{
    sub_043a600(m_rayJob.Get(), pLoc, arc);
}

// @func 0x0043a600
// Opens 40 rays (0x935c70(40, 1, 0x1000, 7, 0, 0)) from the locator position to points 3 m away
// at angles -arc/2 .. +arc/2 (step arc/40) about the locator's +Z in its XZ plane, sets the
// collision filter 0x10001a and kicks the job.
void sub_043a600(Unk_CastJob* pJob, const Locator* pLoc, float arc)
{
    float half = arc * 0.5f;
    Unk_Vec4 from = pLoc->m_pos;
    sub_0935c70(pJob, kNumRayProbes, 1, 0x1000, 7, 0, 0);

    // arc / 40 through one Newton step on the reciprocal estimate [V 0x43a611, 0x43a67a..0x43a69f].
    float r = _mm_cvtss_f32(_mm_rcp_ps(_mm_set1_ps(40.0f)));
    float step = (r + r * (0.0f - (r * 40.0f + -1.0f))) * arc;

    float angle = 0.0f;
    for (uint32_t i = 0; i < kNumRayProbes; i++) {
        float a = angle - half;
        float s = sinf(a);
        float c = cosf(a);
        angle += step;
        __m128 local = _mm_add_ps(_mm_mul_ps(_mm_setr_ps(s, 0.0f, c, 0.0f), _mm_set1_ps(3.0f)), _mm_setzero_ps());
        Unk_Vec4 to(_mm_add_ps(UnkQ_Rotate(pLoc->m_rot.m, local), pLoc->m_pos.m));
        sub_0935fd0(pJob, (int32_t)i, &from, &to);
    }
    Unk_CastIgnoreHandle ignore;
    ignore.field_00 = 0;
    ignore.field_08 = 0;
    sub_0936160(pJob, 0x10001a, 0, &ignore);
    sub_0935e50(pJob, "", 0, "", kNumRayProbes);
}

// @func 0x0043a7e0
// Callers GatherNavigationAnalysis (0x9fc30), 0x503910.  Empties m_list900 / m_list910 and
// collects the ray results into them (all covers; covers near *pPos).
void Unk_CoverApTracker::sub_043a7e0(const Unk_Vec4* pPos, float f)
{
    m_list900.m_size = 0;
    m_list910.m_size = 0;
    field_930 = sub_0935fa0(m_rayJob.Get());

    Unk_CoverApCollector all(&m_list900);
    Unk_CoverApNearCollector near(&m_list910, *pPos);
    Unk_CoverApCollector* collectors[2];
    collectors[0] = &all;
    collectors[1] = &near;
    Unk_CoverList<Unk_CoverApCollector*> list;
    list.m_size = 2;
    list.m_allocSize = 2;
    list.m_pData = collectors;
    sub_043a8a0(&list, f);
}

// @func 0x0043a8a0
// Reads the 40 ray results (the inlined 'Gather' [N assert function name]) when the job is done:
// a hit with normal.y > 0.7 or with surface bit 28 is dropped; the origin is the start of ray 0.
// Then each collector receives the covers built from the hits (0x43cfb0), then its vf_18.
void Unk_CoverApTracker::sub_043a8a0(const Unk_CoverList<Unk_CoverApCollector*>* pCollectors, float f)
{
    Unk_CastJob* pJob = m_rayJob.Get();
    if (!Unk_RayJobReady(pJob))
        return;

    Unk_Vec4 origin(_mm_setzero_ps());
    Unk_CoverApProbeHit hits[kNumRayProbes];
    if (Unk_RayJobReady(pJob)) {
        sub_0927f80(pJob);
        RECON_ASSERT(kNumRayProbes <= pJob->m_numProbes, "kNumProbes <= m_rayJob.NumProbes()",
                     COVER_AP_TRACKER_FILE, "Gather", 0x2e3);
        origin = sub_09366b0(pJob, 0);
        for (uint64_t i = 0; i < kNumRayProbes; i++) {
            if (sub_0936800(pJob, (int32_t)i, 0)) {
                bool valid = false;
                Unk_Vec4 normal = sub_0936ab0(pJob, (int32_t)i, 0);
                if (!UnkV_AllTrue(_mm_cmplt_ps(_mm_set1_ps(0.7f), UnkV_Splat1(normal.m)))) {
                    hits[i].m_point = sub_0936a50(pJob, (int32_t)i, 0);
                    __m128 n = _mm_blend_ps(_mm_setzero_ps(), normal.m, 5);
                    hits[i].m_normal.m = _mm_mul_ps(n, UnkV_RsqrtNR(UnkV_Dot3(n, n)));
                    hits[i].m_surface = sub_0936970(pJob, (int32_t)i, 0);
                    valid = true;
                }
                hits[i].m_valid = valid;
            } else {
                hits[i].m_valid = false;
            }
        }
    } else {
        for (uint32_t i = 0; i < kNumRayProbes; i++)
            hits[i].m_valid = false;
    }
    sub_0935fc0(pJob);

    Unk_CoverList<Unk_CoverApProbeHit> list;
    list.m_size = kNumRayProbes;
    list.m_allocSize = kNumRayProbes;
    list.m_pData = hits;
    for (uint32_t i = 0; i < kNumRayProbes; i++) {
        if (hits[i].m_valid && (hits[i].m_surface & 0x10000000))
            hits[i].m_valid = false;
    }

    for (uint32_t i = 0; i < pCollectors->m_size; i++)
        sub_043cfb0(&list, pCollectors->m_pData[i], &origin, f);
    for (uint32_t i = 0; i < pCollectors->m_size; i++)
        pCollectors->m_pData[i]->vf_18(&list, &origin);
}

// @func 0x0043ac80
// Caller 0x43af70.  Adds the cover pack of pNpc to m_list920 when 0x6078f0 accepts it (and, unless
// b, its kind is at most 1, signed compare): its two end points at the NPC's height, the pack's
// -Z axis as normal, closest point to the pack's reference frame, the NPC's handle.
void Unk_CoverApTracker::sub_043ac80(const Unk_CoverActionPack* pAp, Character* pNpc, Unk_ProcessHandle hPlayer,
                                     bool b)
{
    if (pAp == NULL)
        return;
    if (!sub_06078f0(hPlayer, pNpc, pAp))
        return;
    if (!b && (int32_t)pAp->m_kind > 1)
        return;

    Unk_Vec4 p0, p1;
    sub_08a8880(pAp, &p0, &p1);
    Locator npcLoc = pNpc->m_boundFrame.GetLocatorWs();
    p0.m = _mm_blend_ps(npcLoc.m_pos.m, p0.m, 0xd);
    p1.m = _mm_blend_ps(npcLoc.m_pos.m, p1.m, 0xd);
    BoundFrame ref = GetApReferenceForCover(pAp, pAp->m_kind, 0.0f);
    Unk_Vec4 normal(_mm_sub_ps(_mm_setzero_ps(), sub_0898be0(pAp).m));
    Locator refLoc = ref.GetLocatorWs();
    m_list920.PushBack(Unk_CoverApRef(p0, p1, normal, refLoc.m_pos, pNpc));
}

// @func 0x0043af70
// Caller 0x503910.  Rebuilds m_list920 from the cover packs of the NPCs friendly to the player
// (faction of the player-snapshot of hPlayer) whose position is within 5 of the player: the pack
// the NPC uses (slot 0x850), else its nav pack when its speed (controllers +0x610, slot 0x30 ->
// slot 0x1e0) is below 5 and sub_00c42f0 is false.  Stops when the list is full.
void Unk_CoverApTracker::sub_043af70(Unk_ProcessHandle hPlayer, bool b)
{
    m_list920.m_size = 0;
    Unk_NpcManagerAccess access;

    if (hPlayer.m_pRec == NULL || hPlayer.m_id == 0)
        return;
    Process* pPlayer = hPlayer.m_pRec->m_pProcess;
    if (pPlayer == NULL || pPlayer->field_8c != hPlayer.m_id)
        return;
    if (pPlayer->field_80 == NULL)
        return;
    uint32_t numNpc = access.m_pMgr->m_numNpc;
    if (!sub_0a73a90((const ProcessSnapshot*)pPlayer->field_80))
        return;
    const U64 index = *(const U32*)((const U8*)sub_04d6c80() + 0x14);
    NdGameObjectSnapshot* pSnap = (NdGameObjectSnapshot*)pPlayer->field_80;
    if (pSnap == NULL ||
        !(((const U64*)((const U8*)pSnap->m_pTypeRecord + 0x20))[index >> 6] & (1ull << (index & 63))))
        return;
    Locator playerLoc = pSnap->m_boundFrame.GetLocatorWs();

    for (uint32_t i = 0; i < numNpc; i++) {
        if (m_list920.m_size == m_list920.m_allocSize)
            break;
        Process* pProcess = sub_00c9250(access.m_pMgr, i);
        if (pProcess == NULL)
            continue;
        Character* pNpc = static_cast<Character*>(pProcess);
        if (!g_1645f10.sub_07ce520(pNpc->field_178, pSnap->field_100))
            continue;
        Locator npcLoc = pNpc->m_boundFrame.GetLocatorWs();
        __m128 d = _mm_sub_ps(npcLoc.m_pos.m, playerLoc.m_pos.m);
        if (_mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d))) > 5.0f)
            continue;
        const Unk_CoverActionPack* pAp = sub_00c81c0(UNK_VCALL(const Unk_ActionPack*, pNpc, 0x850)(pNpc));
        if (pAp != NULL) {
            sub_043ac80(pAp, pNpc, hPlayer, b);
        } else {
            Unk_CoverActionPack* pNavAp = sub_00c81a0(sub_08688a0((Unk_NavCharacter*)(void*)pNpc));
            if (pNavAp != NULL) {
                void* pControllers = UNK_AT(void*, pNpc, 0x610);
                void* pCtrl = UNK_VCALL(void*, pControllers, 0x30)(pControllers);
                float speed = UNK_VCALL(float, pCtrl, 0x1e0)(pCtrl);
                bool busy = sub_00c42f0(pNpc);
                if (speed < 5.0f && !busy)
                    sub_043ac80(pNavAp, pNpc, hPlayer, b);
            }
        }
    }
}

// @func 0x0043b280
// Caller 0x509600.  Handles of the processes of the m_list920 covers (resolved with the access
// hooks; {NULL, 0} when gone), at most max; returns the number written.
uint32_t Unk_CoverApTracker::sub_043b280(Unk_ProcessHandle* pOut, uint32_t max)
{
    uint64_t i = 0;
    if (pOut == NULL)
        return 0;
    for (i = 0; i < max && i < m_list920.m_size; i++) {
        const Unk_CoverApRef* pCover = &m_list920.m_pData[i];
        Process* p = Unk_ProcessFromHandle(pCover->field_40, pCover->field_48);
        pOut[i].m_pRec = p != NULL ? p->m_pHandle : NULL;
        pOut[i].m_id = p != NULL ? p->field_8c : 0;
    }
    return (uint32_t)i;
}

// @func 0x0043b3c0
// Callers CheckForCoverShareEntrance (0x507290), 0x507c40, 0x509600, 0x50b180.  Nearest cover of
// m_list900 (sub_0439ff0, no plane test) while g_15200e0 is set.  The flag is read again after
// the search, as compiled.
Unk_CoverApSearchResult Unk_CoverApTracker::sub_043b3c0(Character* pPlayer, const Unk_Vec4* pPos, BoundFrame* pFrame,
                                                        const void* pUnused, const Unk_Vec4* pDir, float f)
{
    const Unk_CoverApRef* pFound = NULL;
    Unk_CoverApSearchResult result;
    if (g_15200e0) {
        bool found = sub_0439ff0(&m_list900, pPlayer, pPos, pDir, NULL, f, pFrame, &pFound);
        if (g_15200e0) {
            result.m_found = found;
            if (found)
                result.m_cover = *pFound;
        }
    }
    return result;
}

// @func 0x0043b470
// No callers.  Among the m_list900 covers facing pDir (when given), the one whose jump point
// (sub_059bc50 from *pPos towards *pTarget over the cover's end points, up (0,1,0), 45) is the
// nearest to *pPos in the XZ plane within sub_04a4c20(player) * f; pFrame placed at that point
// facing away from the cover normal and unbound.  pUnused is not read.
Unk_CoverApSearchResult Unk_CoverApTracker::sub_043b470(Character* pPlayer, const Unk_Vec4* pPos,
                                                        const Unk_Vec4* pTarget, BoundFrame* pFrame, float f,
                                                        const void* pUnused, const Unk_Vec4* pDir)
{
    Unk_CoverApSearchResult result;
    float scale = sub_04a4c20(pPlayer);
    if (m_list900.m_size != 0) {
        __m128 maxDist = _mm_set1_ps(scale * f);
        __m128 best = _mm_set1_ps(3.40282347e+38f);
        __m128 bestPoint = _mm_setzero_ps();
        int bestIndex = -1;
        for (uint32_t i = 0; i < m_list900.m_size; i++) {
            const Unk_CoverApRef* pCover = &m_list900.m_pData[i];
            if (pDir != NULL &&
                UnkV_AllTrue(_mm_cmplt_ps(UnkV_Dot3(pCover->field_30.m, pDir->m), _mm_set1_ps(0.5f))))
                continue;
            Unk_Vec4 point;
            if (!sub_059bc50(*pPos, *pTarget, pCover->field_00, pCover->field_10, &point,
                             Unk_Vec4(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f)), 45.0f))
                continue;
            __m128 dist = Unk_DistXZ(pPos->m, point.m);
            if (!UnkV_AllTrue(_mm_cmple_ps(dist, maxDist)))
                continue;
            if (UnkV_AllTrue(_mm_cmplt_ps(dist, best))) {
                best = dist;
                bestPoint = point.m;
                bestIndex = (int)i;
            }
        }
        if (bestIndex >= 0) {
            const Unk_CoverApRef* pCover = &m_list900.m_pData[(uint32_t)bestIndex];
            Unk_Vec4 back(_mm_sub_ps(_mm_setzero_ps(), pCover->field_30.m));
            Unk_Vec4 rot = sub_0c6e0b0(back);
            pFrame->SetLocatorWs(Locator(bestPoint, rot.m));
            pFrame->sub_0a7c150(Unk_Binding());
            result.m_found = true;
            result.m_cover = *pCover;
            return result;
        }
    }
    result.m_found = false;
    return result;
}

// @func 0x0043b980
// Callers CheckForCoverShareMove (0x505f50), 0x506810, CheckForCoverShareEntrance, 0x509600.
// Nearest cover of m_list920 (sub_0439ff0, plane distance at most 1) when the player's slot
// 0x668 answers true.
Unk_CoverApSearchResult Unk_CoverApTracker::sub_043b980(Character* pPlayer, const Unk_Vec4* pPos, BoundFrame* pFrame,
                                                        const void* pUnused, const Unk_Vec4* pDir, float f)
{
    const Unk_CoverApRef* pFound = NULL;
    float maxPlaneDist = 1.0f;
    Unk_CoverApSearchResult result;
    if (UNK_VCALL(bool, pPlayer, 0x668)(pPlayer)) {
        result.m_found = sub_0439ff0(&m_list920, pPlayer, pPos, pDir, &maxPlaneDist, f, pFrame, &pFound);
        if (result.m_found)
            result.m_cover = *pFound;
    } else {
        result.m_found = false;
    }
    return result;
}

// @func 0x0043ba60
// Caller 0x509600.  First cover of m_list910 that matches *pRef (sub_043bc60 inlined with
// c = false, f0 = 0.996 and a non-positive f1: full 3D segment test).
Unk_CoverApSearchResult Unk_CoverApTracker::sub_043ba60(const Unk_CoverApRef* pRef)
{
    Unk_CoverApSearchResult result;
    for (uint32_t i = 0; i < m_list910.m_size; i++) {
        // UNRESOLVED: the f1 argument; only its sign survives inlining (<= 0).
        if (sub_043bc60(&m_list910.m_pData[i], pRef, false, 0.996f, 0.0f)) {
            result.m_cover = m_list910.m_pData[i];
            result.m_found = true;
            break;
        }
    }
    return result;
}

// @func 0x0043bc60
// Callers 0xde2c0, TryFollowCover (0xdf590), 0x43d560, 0x607370, 0x608720.  False when a's handle
// resolves to a live process (access hooks run) or the normals' dot is not above f0.  Then the
// segment distance (0x8dc430) of the two covers must be below 0.25: in the XZ plane when c; when
// f1 > 0, also in the XZ plane, except that covers whose heights are more than f1 apart on both
// ends and on the same side at both ends never match; otherwise in 3D.
bool sub_043bc60(const Unk_CoverApRef* a, const Unk_CoverApRef* b, bool c, float f0, float f1)
{
    if (Unk_ProcessFromHandle(a->field_40, a->field_48) != NULL)
        return false;
    if (!(_mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(a->field_30.m, b->field_30.m))) > f0))
        return false;

    Unk_FeatureSeg segA, segB;
    if (c) {
        segA.m_p0 = Unk_ToVec3(Unk_ClearY(a->field_00.m));
        segA.m_p1 = Unk_ToVec3(Unk_ClearY(a->field_10.m));
        segB.m_p0 = Unk_ToVec3(Unk_ClearY(b->field_00.m));
        segB.m_p1 = Unk_ToVec3(Unk_ClearY(b->field_10.m));
    } else {
        __m128 a0 = a->field_00.m;
        if (f1 > 0.0f) {
            __m128 a1 = a->field_10.m, b0 = b->field_00.m, b1 = b->field_10.m;
            __m128 a0y = UnkV_Splat1(a0), a1y = UnkV_Splat1(a1);
            __m128 b0y = UnkV_Splat1(b0), b1y = UnkV_Splat1(b1);
            if (_mm_cvtss_f32(UnkV_Abs(_mm_sub_ss(_mm_min_ps(a0y, a1y), _mm_max_ps(b0y, b1y)))) > f1 &&
                _mm_cvtss_f32(UnkV_Abs(_mm_sub_ss(_mm_max_ps(a0y, a1y), _mm_min_ps(b0y, b1y)))) > f1 &&
                _mm_cvtss_f32(Unk_Sign(UnkV_Splat1(_mm_sub_ps(a0, b0)))) ==
                    _mm_cvtss_f32(Unk_Sign(UnkV_Splat1(_mm_sub_ps(a1, b1)))))
                return false;
            segA.m_p0 = Unk_ToVec3(Unk_ClearY(a0));
            segA.m_p1 = Unk_ToVec3(Unk_ClearY(a1));
            segB.m_p0 = Unk_ToVec3(Unk_ClearY(b0));
            segB.m_p1 = Unk_ToVec3(Unk_ClearY(b1));
        } else {
            segA.m_p0 = Unk_ToVec3(a0);
            segA.m_p1 = Unk_ToVec3(a->field_10.m);
            segB.m_p0 = Unk_ToVec3(b->field_00.m);
            segB.m_p1 = Unk_ToVec3(b->field_10.m);
        }
    }
    Unk_SegSegResult r;
    sub_08dc430(&r, &segA, &segB);
    return r.m_dist < 0.25f;
}

// @func 0x0043bf80
// Callers 0xbb520, 0x501570.  Relocates the three list storage pointers.
void Unk_CoverApTracker::sub_043bf80(int64_t delta, uintptr_t lo, uintptr_t hi)
{
    Unk_RelocPtr(m_list900.m_pData, delta, lo, hi);
    Unk_RelocPtr(m_list910.m_pData, delta, lo, hi);
    Unk_RelocPtr(m_list920.m_pData, delta, lo, hi);
}

// @func 0x0043bff0
// Callers 0x507c40, 0x509600.  Seven sphere probes (radius 0.05 * f1) around the locator, offsets
// in its space (x, y, -0.5 f1) with y = (b ? 0.9 : 1.6) * f1 except probe 6 (1.6 f1):
//   0: x = f0 f1, along 0.75 f1 * fwd      1: x = -f0 f1, along 0.75 f1 * fwd
//   2: x = f1, along 2.5 fwd               3: from x = 0 * f1 to the start of probe 2
//   4: x = -f1, along 2.5 fwd              5: from x = 0 * f1 to the start of probe 4
//   6: x = 0, y = 1.6 f1, along 0.75 f1 * fwd
// (fwd = the locator's +Z), kicked with filter 0x10001a / 0x10000000 (0x92a4f0(7, 0, 1)).
void sub_043bff0(Unk_CastJob* pJob, const Locator* pLoc, bool b, float f0, float f1)
{
    Unk_CastProbe90 probes[kNumSphereProbes];
    for (uint32_t i = 0; i < kNumSphereProbes; i++)
        Unk_InitProbe(&probes[i]);

    __m128 fwd = Unk_QuatAxisZ(pLoc->m_rot.m);
    float k = b ? 0.9f : 1.6f;
    float x = f0 * f1;
    float y = k * f1;
    float z = f1 * -0.5f;
    float radius = f1 * 0.05f;
    __m128 dirShort = _mm_mul_ps(_mm_set1_ps(f1 * 0.75f), fwd);
    __m128 dirLong = _mm_mul_ps(fwd, _mm_set1_ps(2.5f));

    probes[0].m_start.m = _mm_add_ps(pLoc->m_pos.m, UnkQ_Rotate(pLoc->m_rot.m, Unk_MakeVec3(x, y, z)));
    probes[0].m_dir.m = dirShort;
    probes[0].m_radius = radius;
    probes[1].m_start.m = _mm_add_ps(pLoc->m_pos.m, UnkQ_Rotate(pLoc->m_rot.m, Unk_MakeVec3(-x, y, z)));
    probes[1].m_dir.m = dirShort;
    probes[1].m_radius = radius;
    probes[2].m_start.m = _mm_add_ps(pLoc->m_pos.m, UnkQ_Rotate(pLoc->m_rot.m, Unk_MakeVec3(f1, y, z)));
    probes[2].m_dir.m = dirLong;
    probes[2].m_radius = radius;
    __m128 mid = _mm_add_ps(pLoc->m_pos.m, UnkQ_Rotate(pLoc->m_rot.m, Unk_MakeVec3(f1 * 0.0f, y, z)));
    probes[3].m_start.m = mid;
    probes[3].m_dir.m = _mm_sub_ps(probes[2].m_start.m, mid);
    probes[3].m_radius = radius;
    probes[4].m_start.m = _mm_add_ps(pLoc->m_pos.m, UnkQ_Rotate(pLoc->m_rot.m, Unk_MakeVec3(-f1, y, z)));
    probes[4].m_dir.m = dirLong;
    probes[4].m_radius = radius;
    probes[5].m_start.m = mid;
    probes[5].m_dir.m = _mm_sub_ps(probes[4].m_start.m, mid);
    probes[5].m_radius = radius;
    probes[6].m_start.m = _mm_add_ps(pLoc->m_pos.m, UnkQ_Rotate(pLoc->m_rot.m, Unk_MakeVec3(0.0f, f1 * 1.6f, z)));
    probes[6].m_dir.m = dirShort;
    probes[6].m_radius = radius;

    sub_0929d40("", 0, "");
    Unk_ProbeFilter28 filter;
    filter.m_layers = 0x10001a;
    filter.field_08 = 0x10000000;
    filter.field_10 = NULL;
    filter.field_18 = 0;
    filter.field_20 = 0;
    sub_092a4f0(pJob, probes, kNumSphereProbes, &filter, 0, 1);
}

// @func 0x0043c5e0
// Callers 0x507c40, 0x509600.  All false when the job is not done; else, from the hits of the
// seven probes (the inlined 'Gather' [N assert function name]): probes 0 and 1 both hit, probes
// 4 and 5 both clear, probes 2 and 3 both clear, probe 6 hit.  Closes the job after reading.
Unk_CoverApSphereFlags sub_043c5e0(Unk_CastJob* pJob)
{
    Unk_CoverApSphereFlags flags;
    flags.m_b0 = false;
    flags.m_b1 = false;
    flags.m_b2 = false;
    flags.m_b3 = false;
    if (!Unk_SphereJobReady(pJob))
        return flags;

    bool hit[kNumSphereProbes];
    if (Unk_SphereJobReady(pJob)) {
        sub_0927f80(pJob);
        RECON_ASSERT(kNumSphereProbes <= pJob->m_numProbes, "kNumProbes <= m_sphereJob.NumProbes()",
                     COVER_AP_TRACKER_FILE, "Gather", 0x214);
        for (uint32_t i = 0; i < kNumSphereProbes; i++)
            hit[i] = sub_0937810(pJob, (int32_t)i, 0);
    } else {
        for (uint32_t i = 0; i < kNumSphereProbes; i++)
            hit[i] = false;
    }
    sub_0937230(pJob);

    flags.m_b0 = hit[0] && hit[1];
    flags.m_b1 = !hit[4] && !hit[5];
    flags.m_b2 = !hit[2] && !hit[3];
    flags.m_b3 = hit[6];
    return flags;
}

// @func 0x0043c7b0
// Caller 0x43cfb0.  Extends the chain from index start in direction step (+1 / -1, wrapping): of
// the next three hits the first one not visited, valid, with a normal within 0.98 of the chain
// end's, within 0.1 of its plane, closer than 1.0 and accepted by the collector is appended and
// the search continues from it (a tail call in the source [I]: compiled as a loop).
void Unk_CoverApTracker::sub_043c7b0(Unk_CoverList<const Unk_CoverApProbeHit*>* pChain, Unk_CoverApBits* pVisited,
                                     int start, const Unk_CoverList<Unk_CoverApProbeHit>* pHits, int step,
                                     Unk_CoverApCollector* pCollector)
{
    for (uint32_t k = 0; k < 3; k++) {
        int j = Unk_WrapIndex(start + (int)k * step, (int)pHits->m_size);
        if (pVisited->IsBitSet((int64_t)j))
            continue;
        const Unk_CoverApProbeHit* pHit = Unk_ListAt(pHits, (uint32_t)j);
        if (!pHit->m_valid)
            continue;
        const Unk_CoverApProbeHit* pLast = pChain->m_pData[pChain->m_size - 1];
        if (!UnkV_AllTrue(_mm_cmple_ps(_mm_set1_ps(0.98f), UnkV_Dot3(pLast->m_normal.m, pHit->m_normal.m))))
            continue;
        if (!UnkV_AllTrue(_mm_cmplt_ps(UnkV_Abs(UnkV_Dot3(pLast->m_normal.m, _mm_sub_ps(pLast->m_point.m, pHit->m_point.m))),
                                       _mm_set1_ps(0.1f))))
            continue;
        __m128 d = _mm_sub_ps(pHit->m_point.m, pLast->m_point.m);
        if (!UnkV_AllTrue(_mm_cmplt_ps(UnkV_SafeSqrt(UnkV_Dot3(d, d)), _mm_set1_ps(1.0f))))
            continue;
        if (!pCollector->vf_00(pHit))
            continue;
        pChain->PushBack(pHit);
        pVisited->SetBit((int64_t)j);
        sub_043c7b0(pChain, pVisited, Unk_WrapIndex(j + step, (int)pHits->m_size), pHits, step, pCollector);
        return;
    }
}

// @func 0x0043cb00
// Caller 0x43cfb0.  Fits the chain (sub_0439cf0 inlined; at least two points), projects the
// points on the main axis and requires them to reach beyond -f/2 and +f/2 of the mean; the cover
// spans the extreme projections, its normal is the second axis turned towards *pOrigin.
bool Unk_CoverApTracker::sub_043cb00(const Unk_CoverList<const Unk_CoverApProbeHit*>* pPoints,
                                     const Unk_Vec4* pOrigin, Unk_CoverApRef* pOut, float f)
{
    if (pPoints->m_size < 2)
        return false;
    Unk_CoverApFit fit = sub_0439cf0(pPoints);

    __m128 lo = _mm_setzero_ps(), hi = _mm_setzero_ps();
    for (uint32_t i = 0; i < pPoints->m_size; i++) {
        __m128 t = UnkV_Dot3(fit.m_axis0.m, _mm_sub_ps(pPoints->m_pData[i]->m_point.m, fit.m_mean.m));
        if (i == 0) {
            lo = t;
            hi = t;
        }
        lo = _mm_min_ps(lo, t);
        hi = _mm_max_ps(hi, t);
    }
    if (UnkV_AllTrue(_mm_cmplt_ps(_mm_set1_ps(f * -0.5f), lo)))
        return false;
    if (UnkV_AllTrue(_mm_cmplt_ps(hi, _mm_set1_ps(f * 0.5f))))
        return false;

    __m128 v1 = fit.m_axis1.m;
    __m128 normal = UnkV_NormalizeOr(v1, UnkV_Dot3(v1, v1), v1);
    __m128 pHi = _mm_add_ps(fit.m_mean.m, _mm_mul_ps(fit.m_axis0.m, hi));
    __m128 pLo = _mm_add_ps(fit.m_mean.m, _mm_mul_ps(fit.m_axis0.m, lo));
    __m128 side = UnkV_Dot3(normal, _mm_sub_ps(pHi, pOrigin->m));
    normal = _mm_mul_ps(normal, _mm_sub_ps(_mm_setzero_ps(), Unk_Sign(side)));
    *pOut = Unk_CoverApRef(Unk_Vec4(pHi), Unk_Vec4(pLo), Unk_Vec4(normal), *pOrigin, NULL);
    return true;
}

// @func 0x0043cfb0
// Caller 0x43a8a0.  For every valid hit not yet used that the collector accepts: a chain grown
// forwards and backwards from it (0x43c7b0), turned into a cover (0x43cb00) and passed to
// AddCover.
void Unk_CoverApTracker::sub_043cfb0(const Unk_CoverList<Unk_CoverApProbeHit>* pHits,
                                     Unk_CoverApCollector* pCollector, const Unk_Vec4* pOrigin, float f)
{
    const Unk_CoverApProbeHit* fwdBuf[kNumRayProbes];
    Unk_CoverList<const Unk_CoverApProbeHit*> fwd;
    fwd.m_size = 0;
    fwd.m_allocSize = kNumRayProbes;
    fwd.m_pData = fwdBuf;
    const Unk_CoverApProbeHit* backBuf[kNumRayProbes];
    Unk_CoverList<const Unk_CoverApProbeHit*> back;
    back.m_size = 0;
    back.m_allocSize = kNumRayProbes;
    back.m_pData = backBuf;
    Unk_CoverApBits visited;
    visited.m_words[0] = 0;

    for (uint64_t i = 0; i < kNumRayProbes; i++) {
        if (visited.IsBitSet(i))
            continue;
        if (!pHits->m_pData[i].m_valid)
            continue;
        if (!pCollector->vf_00(&pHits->m_pData[i]))
            continue;
        visited.SetBit(i);

        fwd.m_size = 0;
        fwd.PushBack(&pHits->m_pData[i]);
        sub_043c7b0(&fwd, &visited, i + 1 == kNumRayProbes ? 0 : (int)i + 1, pHits, 1, pCollector);
        back.m_size = 0;
        back.PushBack(&pHits->m_pData[i]);
        sub_043c7b0(&back, &visited, ((int)i - 1 + (int)kNumRayProbes) % (int)kNumRayProbes, pHits, -1,
                    pCollector);
        for (uint64_t k = 1; k < back.m_size; k++)
            fwd.PushBack(back.m_pData[k]);

        Unk_CoverApRef cover;
        if (sub_043cb00(&fwd, pOrigin, &cover, f))
            pCollector->AddCover(cover);
    }
}

// @func 0x0043d420
// Callers StartNewFollow, TryCreateCover, TryFollowCover (npc-follow.cpp), 0x4e16a0, 0x502cd0,
// 0x607530.  End points ordered so that (p1 - p0) turns positively about y from the normal; +0x20
// is the point of the segment closest to pos in the XZ plane (parameter clamped to 0..1).
Unk_CoverApRef::Unk_CoverApRef(const Unk_Vec4& p0, const Unk_Vec4& p1, const Unk_Vec4& normal, const Unk_Vec4& pos,
                               Process* pProcess)
    : field_40(NULL), field_48(0)
{
    __m128 a = p0.m, b = p1.m, n = normal.m;
    __m128 d = _mm_sub_ps(b, a);
    __m128 t = _mm_sub_ps(_mm_mul_ps(n, _mm_permute_ps(d, 9)), _mm_mul_ps(d, _mm_permute_ps(n, 9)));
    bool ccw = UnkV_AllTrue(_mm_cmplt_ps(_mm_setzero_ps(), UnkV_Splat2(t)));
    field_00.m = ccw ? a : b;
    field_10 = ccw ? p1 : p0;
    field_30 = normal;

    __m128 mask = _mm_setr_ps(1.0f, 0.0f, 1.0f, 0.0f);
    __m128 base = p0.m;
    __m128 dir = _mm_sub_ps(p1.m, base);
    __m128 dXZ = _mm_mul_ps(dir, mask);
    __m128 eXZ = _mm_mul_ps(_mm_sub_ps(pos.m, base), mask);
    __m128 len2 = _mm_max_ps(UnkV_Dot3(dXZ, dXZ), _mm_set1_ps(1.17549435e-38f));
    __m128 u = _mm_mul_ps(UnkV_Dot3(dXZ, eXZ), UnkV_RecipNR(len2));
    u = _mm_max_ps(_mm_min_ps(u, _mm_set1_ps(1.0f)), _mm_setzero_ps());
    field_20.m = _mm_add_ps(base, _mm_mul_ps(dir, u));

    field_40 = pProcess != NULL ? pProcess->m_pHandle : NULL;
    field_48 = pProcess != NULL ? pProcess->field_8c : 0;
}

// @func 0x0043d560
// Callers 0xde2c0, TryFollowCover, CheckForCoverShareMove, CheckForCoverShareEntrance, 0x507c40,
// 0x509600, 0x607370, 0x608720.  *a unchanged unless b matches it (sub_043bc60); then the union of
// the two along a's direction (each end taken from b when b reaches beyond a), a's normal, no
// handle.
Unk_CoverApRef sub_043d560(const Unk_CoverApRef* a, const Unk_CoverApRef* b, const Unk_Vec4* pPos, bool c,
                           float f0, float f1)
{
    if (!sub_043bc60(a, b, c, f0, f1)) {
        // This path copies five complete vectors, including the handle at +0x40.
        Unk_CoverApRef copy;
        __builtin_memcpy((U8*)&copy, (const U8*)a, sizeof(copy));
        return copy;
    }

    __m128 a0 = a->field_00.m, a1 = a->field_10.m;
    __m128 b0 = b->field_00.m, b1 = b->field_10.m;
    __m128 d = _mm_sub_ps(a1, a0);
    __m128 s = UnkV_AllTrue(_mm_cmplt_ps(UnkV_Dot3(d, _mm_sub_ps(b0, a0)), _mm_setzero_ps())) ? b0 : a0;
    __m128 t1 = _mm_mul_ps(UnkV_Dot3(d, _mm_sub_ps(b1, a0)), UnkV_RecipNR(UnkV_Dot3(d, d)));
    __m128 e = UnkV_AllTrue(_mm_cmplt_ps(_mm_set1_ps(1.0f), t1)) ? b1 : a1;
    return Unk_CoverApRef(Unk_Vec4(s), Unk_Vec4(e), a->field_30, *pPos, NULL);
}

// @func 0x0043d7a0
// Slot 0 of vt_14b4b18 and of the vtable at 0x14c7810.
bool Unk_CoverApCollector::vf_00(const Unk_CoverApProbeHit* pHit)
{
    return true;
}

// @func 0x0043d7b0
// Slot 1 of vt_14b4b18 and of the vtable at 0x14c7810.
float Unk_CoverApCollector::vf_08()
{
    return 0.05f;
}

// @func 0x0043d7c0
// Slot 2 of vt_14b4b18 and of the vtable at 0x14b4b48.  Asserts that the list has room (line
// 0x56 of cover-ap-tracker.h), then appends when it has.
void Unk_CoverApCollector::AddCover(const Unk_CoverApRef& cover)
{
    RECON_ASSERT(m_coverList->m_size != m_coverList->m_allocSize, "!m_coverList.IsFull()", COVER_AP_TRACKER_H,
                 "AddCover", 0x56);
    auto& list = *m_coverList;
    if (list.m_size != list.m_allocSize) {
        RECON_ASSERTF(list.m_size < list.m_allocSize, "m_size < m_allocSize",
                      "../../shared/src\\corelib/containers/list-array.h", "PushBack", 0xc4,
                      "ListArray: m_size(%u) met or exceeded m_allocSize(%u)", list.m_size, list.m_allocSize);
        // The three overlapping vector stores copy all 0x50 bytes, including the handle's tail.
        __builtin_memmove((U8*)&list.m_pData[list.m_size], (const U8*)&cover, sizeof(cover));
        ++list.m_size;
    }
}

// @func 0x0043d8e0
// Slot 3 of vt_14b4b18 and of the vtable at 0x14b4b48: empty.
void Unk_CoverApCollector::vf_18(const Unk_CoverList<Unk_CoverApProbeHit>* pHits, const Unk_Vec4* pOrigin)
{
}

// @func 0x0043d8f0
// Slot 0 of the vtable at 0x14b4b48: the hit lies within 0.781 of m_pos in the XZ plane.
bool Unk_CoverApNearCollector::vf_00(const Unk_CoverApProbeHit* pHit)
{
    return UnkV_AllTrue(_mm_cmplt_ps(Unk_DistXZ(pHit->m_point.m, m_pos.m), _mm_set1_ps(0.781f)));
}

// @func 0x0043d970
// Slot 1 of the vtable at 0x14b4b48.
float Unk_CoverApNearCollector::vf_08()
{
    return 0.1f;
}
