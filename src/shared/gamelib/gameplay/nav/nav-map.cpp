// shared/src/gamelib/gameplay/nav/nav-map.cpp (TU 887, 0x886b80..0x88780f, 17 functions).
// Reconstruction by o55-nav-2.  Path from the assert strings.
//
// NavMap: a 169 x 169 local grid (local space = (world - m_origin) * m_invCellSize, the
// grid itself is built by nav-map-core.cpp, TU 909) that is filled and path-searched on a
// job.  This TU holds the constructor, the job launch/wait, the copy-out of the resulting
// path and the point/segment clipping against the grid square [0, 169] in x and z.
//
// ClipPointLs classifies a local point with a 4-bit outcode (bit 0 z < 0, bit 1 z > 169,
// bit 2 x < 0, bit 3 x > 169) and moves it onto the square; outcodes 3, 7 and > 10 are
// impossible and assert.  The segment clip is Liang-Barsky with an epsilon (g_167b440,
// 0.0005) below which an axis is ignored; a degenerate segment collapses onto its clipped
// start point.
//
// Names with image evidence: NavMap, ClipPointLs (assert text), BeginBuildAndPathFind
// (assert function name), BuildAndPathfindJob (job-name registration).  The rest are
// placeholders.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/job.h"         // Unk_JobNameRecord, sub_0002570
#include "unk/startup.h"     // Unk_JobDesc, Unk_JobHandle, sub_0c6ad30, sub_0c6b090
#include "unk/simd-vec.h"
#include "unk/nav.h"         // NavMap, Unk_NavMapJob, Unk_NavMapPath

typedef uint8_t  U8;
typedef int32_t  I32;
typedef uint32_t U32;
typedef uint64_t U64;

#define NAV_MAP_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nav/nav-map.cpp"

static Unk_JobNameRecord s_buildAndPathfindJobRec;   // .bss 0x167b420
static __m128            s_clipEpsilon;              // .bss 0x167b440 (0.0005 splat, set by the TU initialiser)

static const float kGridMax = 169.0f;

// All four lanes of a < b (the vector library's scalar compare).
static inline bool AllLess(__m128 a, __m128 b)
{
    return _mm_movemask_ps(_mm_cmplt_ps(a, b)) == 0xf;
}

static inline bool AllLessEqual(__m128 a, __m128 b)
{
    return _mm_movemask_ps(_mm_cmple_ps(a, b)) == 0xf;
}

// Point(x, y, z) from splatted components; the w lane ends up equal to y.
static inline __m128 MakePoint(__m128 x, __m128 y, __m128 z)
{
    return _mm_unpackhi_ps(_mm_unpackhi_ps(x, z), y);
}

// Releases the pending job counter, if any.
static inline void WaitForJob(NavMap* pMap)
{
    if (pMap->m_pCounter) {
        sub_0c6b090(pMap->m_pCounter, 0, 0);
        pMap->m_pCounter = NULL;
    }
}

// @func 0x00886b80
// INFERRED: constructor (memset of the whole 0x3a00 bytes first).
NavMap::NavMap()
{
    memset(this, 0, sizeof(NavMap));
    m_dirOffsets[0] = 1;
    m_dirOffsets[1] = 170;
    m_dirOffsets[2] = -1;
    m_dirOffsets[3] = -170;
    sub_08ab6c0(16.0f);
    Unk_Vec4 center(_mm_setzero_ps());
    sub_08ab6f0(center);
    field_39ec = 0x1c390;
    sub_08ab780();
    m_numPath = 0;
    field_39f2 = 10;
}

// @func 0x00886c00
// INFERRED: destructor body (called from both RespawnFinder destructors).
void NavMap::sub_0886c00()
{
    WaitForJob(this);
}

// @func 0x00886c30
void NavMap::sub_0886c30()
{
    WaitForJob(this);
}

// @func 0x00886c60
void NavMap::sub_0886c60()
{
    WaitForJob(this);
}

// @func 0x00886c90
// Empty.  INFERRED: NavMap relocation (nothing to fix up); the only caller, the NavControl
// relocation 0x89e040, passes (map, delta, lo, hi) in rdi/rsi/rdx/rcx.
void sub_0886c90(NavMap* pMap, int64_t delta, uintptr_t lo, uintptr_t hi)
{
}

// @func 0x00886ca0
// Empty, no callers.
void sub_0886ca0()
{
}

// @func 0x00886cb0
// Empty, no callers.
void sub_0886cb0()
{
}

// @func 0x00886cc0
// Empty, no callers.
void sub_0886cc0()
{
}

// @func 0x00886cd0
// Empty, no callers.
void sub_0886cd0()
{
}

// @func 0x00886ce0
// Name: BuildAndPathfindJob [string-evidence: job-name registration in the TU initialiser].
// Runs the job body with a 128-byte-aligned scratch buffer on the job's stack.
void BuildAndPathfindJob(U64 arg)
{
    Unk_NavMapJob* pJob = (Unk_NavMapJob*)arg;
    alignas(128) U8 scratch[0x39f00];   // INFERRED size: frame is 0x39f80 below the aligned rsp
    pJob->m_pScratch = scratch;
    pJob->m_pMap->sub_08b0390(pJob);
}

// @func 0x00886d20
// Name: BeginBuildAndPathFind [string-evidence: assert function name].
void NavMap::BeginBuildAndPathFind(Unk_NavMapJob* pJob)
{
    pJob->m_pBlockerBuffer = g_167b450;
    pJob->m_pMap = this;
    pJob->field_c88 = 0;
    RECON_ASSERT(!m_pCounter, "!m_pCounter", NAV_MAP_FILE, "BeginBuildAndPathFind", 0xd0);
    // INFERRED: the map pointer is stored a second time after the assert in the image.
    pJob->m_pMap = this;

    // UNRESOLVED: the image clears only +0x10..+0x3f of the descriptor (two ymm stores);
    // the original descriptor initialisation is not known.
    Unk_JobDesc desc = {};
    desc.field_00 = BuildAndPathfindJob;
    desc.field_08 = (U64)pJob;
    desc.field_38 = 0x10;
    sub_0c6ad30(&desc, 1, &m_pCounter, "", 0, "", 4, 0x3f);
}

// @func 0x00886e10
// INFERRED: waits for the job, then copies the path (at most 64 points) out.  Returns
// whether the path has more than one point (setg al at 0x886e93, returned by 0x89f300).
bool NavMap::sub_0886e10(Unk_NavMapPath* pOut)
{
    WaitForJob(this);
    pOut->m_count = 0;
    for (I32 i = 0; i < m_numPath; i++) {
        if (pOut->m_count < 64)
            pOut->m_points[pOut->m_count++] = m_path[i];
    }
    const bool ok = m_numPath > 1;
    pOut->field_414 = ok;
    pOut->field_410 = field_39e0;
    pOut->field_415 = field_39f1;
    return ok;
}

// @func 0x00886ec0
// INFERRED: clips the local-space segment a-b to the grid square (Liang-Barsky).
void NavMap::sub_0886ec0(Unk_Vec4& a, Unk_Vec4& b) const
{
    const __m128 eps = s_clipEpsilon;
    const __m128 pa = a.m;
    const __m128 d = _mm_sub_ps(b.m, pa);
    const __m128 az = UnkV_Splat2(pa);

    if (AllLess(UnkV_Dot3(d, d), _mm_mul_ps(eps, eps))) {
        ClipPointLs(a);
        b = a;
        return;
    }

    const __m128 zero = _mm_setzero_ps();
    const __m128 vmax = _mm_set1_ps(kGridMax);
    const __m128 negZero = _mm_set1_ps(-0.0f);
    const __m128 absMask = _mm_castsi128_ps(_mm_set1_epi32(0x7fffffff));
    const __m128 dz = UnkV_Splat2(d);
    const __m128 dx = UnkV_Splat0(d);

    __m128 t[4];
    U32 valid = 0;
    U32 exits = 0;
    if (AllLessEqual(eps, _mm_and_ps(dz, absMask))) {
        const __m128 r = UnkV_RecipNR(dz);
        t[0] = _mm_xor_ps(_mm_mul_ps(az, r), negZero);
        t[1] = _mm_mul_ps(_mm_sub_ps(vmax, az), r);
        valid |= 3;
        exits |= (U32)AllLess(dz, zero) | (U32)AllLess(zero, dz) << 1;
    }
    const __m128 ax = UnkV_Splat0(pa);
    if (AllLessEqual(eps, _mm_and_ps(dx, absMask))) {
        const __m128 r = UnkV_RecipNR(dx);
        t[2] = _mm_xor_ps(_mm_mul_ps(ax, r), negZero);
        t[3] = _mm_mul_ps(_mm_sub_ps(vmax, ax), r);
        valid |= 0xc;
        exits |= (U32)AllLess(dx, zero) << 2 | (U32)AllLess(zero, dx) << 3;
    }

    __m128 tMin = zero;
    __m128 tMax = _mm_set1_ps(1.0f);
    for (I32 i = 0; i < 4; i++) {
        if (valid & (1u << i)) {
            if (exits & (1u << i))
                tMax = _mm_min_ps(tMax, t[i]);
            else
                tMin = _mm_max_ps(tMin, t[i]);
        }
    }

    if (AllLess(tMin, tMax)) {
        b.m = _mm_add_ps(_mm_mul_ps(d, tMax), pa);
        a.m = _mm_add_ps(_mm_mul_ps(d, tMin), a.m);
    } else {
        ClipPointLs(a);
        ClipPointLs(b);
    }
}

// @func 0x00887490
// Name: ClipPointLs [string-evidence: assert text 'NavMap::ClipPointLs(): impossible outcode'].
void NavMap::ClipPointLs(Unk_Vec4& p) const
{
    const __m128 v = p.m;
    const __m128 zero = _mm_setzero_ps();
    const __m128 vmax = _mm_set1_ps(kGridMax);
    const __m128 x = UnkV_Splat0(v);
    const __m128 z = UnkV_Splat2(v);
    const U32 outcode = (U32)AllLess(z, zero) | (U32)AllLess(vmax, z) << 1 |
                        (U32)AllLess(x, zero) << 2 | (U32)AllLess(vmax, x) << 3;
    const __m128 y = UnkV_Splat1(v);
    switch (outcode) {
    case 0:
        break;
    case 1:     // z < 0
        p.m = _mm_blend_ps(v, zero, 4);
        break;
    case 2:     // z > max
        p.m = _mm_blend_ps(v, vmax, 4);
        break;
    case 4:     // x < 0
        p.m = _mm_blend_ps(v, zero, 1);
        break;
    case 5:
        p.m = MakePoint(zero, y, zero);
        break;
    case 6:
        p.m = MakePoint(zero, y, vmax);
        break;
    case 8:     // x > max
        p.m = _mm_blend_ps(v, vmax, 1);
        break;
    case 9:
        p.m = MakePoint(vmax, y, zero);
        break;
    case 10:
        p.m = MakePoint(vmax, y, vmax);
        break;
    default:
        RECON_ASSERT(false, "!\"NavMap::ClipPointLs(): impossible outcode\"", NAV_MAP_FILE,
                     "ClipPointLs", 0x1d2);
        break;
    }
}

// @func 0x008875c0
// INFERRED: clips the world-space segment a-b (through local space).
void NavMap::sub_08875c0(Unk_Vec4& a, Unk_Vec4& b) const
{
    const __m128 inv = _mm_set1_ps(m_invCellSize);
    Unk_Vec4 la(_mm_mul_ps(_mm_sub_ps(a.m, m_origin.m), inv));
    Unk_Vec4 lb(_mm_mul_ps(_mm_sub_ps(b.m, m_origin.m), inv));
    sub_0886ec0(la, lb);
    const __m128 scale = _mm_set1_ps(m_cellSize);
    a.m = _mm_add_ps(_mm_mul_ps(scale, la.m), m_origin.m);
    b.m = _mm_add_ps(_mm_mul_ps(scale, lb.m), m_origin.m);
}

// @func 0x00887650
// INFERRED: clips a world-space point (through local space).
void NavMap::sub_0887650(Unk_Vec4& p) const
{
    Unk_Vec4 ls(_mm_mul_ps(_mm_sub_ps(p.m, m_origin.m), _mm_set1_ps(m_invCellSize)));
    ClipPointLs(ls);
    p.m = _mm_add_ps(m_origin.m, _mm_mul_ps(ls.m, _mm_set1_ps(m_cellSize)));
}

// @func 0x008877e0
// Static initialiser of the TU: registers the job name and sets the clip epsilon.
void sub_08877e0(void)
{
    sub_0002570(&s_buildAndPathfindJobRec, "BuildAndPathfindJob", BuildAndPathfindJob);
    s_clipEpsilon = _mm_set1_ps(0.0005f);
}
