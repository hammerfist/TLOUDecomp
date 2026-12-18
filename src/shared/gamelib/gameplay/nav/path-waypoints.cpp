// shared/src/gamelib/gameplay/nav/path-waypoints.cpp (TU 894, 0x897210..0x89851a, 13 functions).
// Reconstruction by o55-nav-2.  Path from the assert strings.
//
// Queries on a fixed list of at most 64 path points (Unk_PathWaypoints, unk/nav.h): set a
// point, path length (3D / XZ), point at a distance, distance along the path, closest point
// (3D / XZ), a circle crossing in XZ, a turn-angle measure and validation.  Every function
// starts with the inlined header accessor GetWaypointCount (path-waypoints.h line 0x26),
// which asserts the count and yields 0 for an out-of-range count.
//
// Lengths use the vector library's x * rsqrt(x) square root, masked to 0 below FLT_MIN
// (UnkV_SafeSqrt); normalisation is v * rsqrt(|v|^2), 0 below 1e-30 (UnkV_NormalizeOr).
//
// Names with image evidence: Validate, GetWaypointCount (assert function names).  The class
// name is a placeholder.
#include <math.h>
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/nav.h"

typedef int32_t  I32;
typedef uint32_t U32;

#define PATH_WAYPOINTS_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nav/path-waypoints.cpp"
#define PATH_WAYPOINTS_H "./gamelib/gameplay/nav/path-waypoints.h"

static const float kFltMax = 3.40282347e+38f;
static const float kFltMin = 1.17549435e-38f;
static const float kFltEpsilon = 1.1920929e-07f;

static inline float Sqr(float x) { return x * x; }
static inline float Lane0(__m128 v) { return _mm_cvtss_f32(v); }
static inline float Min(float a, float b) { return a < b ? a : b; }

// Clamp as the image compares it: the upper test is on x itself.
static inline float Clamp(float x, float lo, float hi)
{
    return x <= hi ? (lo <= x ? x : lo) : hi;
}

// |v| (x*rsqrt(x)), splatted.
static inline __m128 Length(__m128 v)
{
    return UnkV_SafeSqrt(UnkV_Dot3(v, v));
}

// Q14: Length with the swapped-pair add order, for the call sites whose
// disassembly shows it.
static inline __m128 LengthP(__m128 v)
{
    return UnkV_SafeSqrt(UnkV_Dot3P(v, v));
}

// |v| in XZ, splatted.
static inline __m128 LengthXz(__m128 v)
{
    const __m128 sq = _mm_mul_ps(v, v);
    return UnkV_SafeSqrt(_mm_add_ps(UnkV_Splat0(sq), UnkV_Splat2(sq)));
}

// v with y and w cleared.
static inline __m128 Xz(__m128 v)
{
    return _mm_blend_ps(v, _mm_setzero_ps(), 0xa);
}

// p with the y of q.
static inline __m128 WithY(__m128 p, __m128 q)
{
    return _mm_blend_ps(p, q, 2);
}

// path-waypoints.h (inlined).
static inline U32 GetWaypointCount(const Unk_PathWaypoints* self)
{
    RECON_ASSERT(self->m_count >= 0 && self->m_count <= Unk_PathWaypoints::kMaxCount,
                 "m_count >= 0 && m_count <= kMaxCount", ".\\gamelib/gameplay/nav/path-waypoints.h",
                 "GetWaypointCount", 0x26);
    return ((U32)self->m_count > Unk_PathWaypoints::kMaxCount) ? 0 : self->m_count;
}

// @func 0x00897210
// INFERRED: sets the last waypoint.
void Unk_PathWaypoints::sub_0897210(const Unk_Vec4& p)
{
    sub_08972e0(GetWaypointCount(this) - 1, p);
}

// @func 0x008972e0
// INFERRED: sets waypoint `index` when it is in range.
void Unk_PathWaypoints::sub_08972e0(U32 index, const Unk_Vec4& p)
{
    if (index < GetWaypointCount(this))
        m_points[index] = p;
}

// @func 0x00897360
// Empty, no callers.
void sub_0897360()
{
}

// @func 0x00897370
// INFERRED: walking the path in XZ, the smallest cosine of the turn at each waypoint whose
// distance from the start lies in (minDist, maxDist]; 1 when there is none.
float Unk_PathWaypoints::sub_0897370(float maxDist, float minDist) const
{
    float result = 1.0f;
    if (GetWaypointCount(this) < 3)
        return result;

    const I32 last = (I32)GetWaypointCount(this) - 1;
    const __m128 zero = _mm_setzero_ps();
    __m128 prev = m_points[0].m;
    float dist = 0.0f;
    for (I32 i = 1; i < last; i++) {
        const __m128 cur = m_points[i].m;
        dist += Lane0(LengthXz(_mm_sub_ps(prev, cur)));
        if (dist > maxDist)
            break;
        if (dist > minDist) {
            const __m128 in = Xz(_mm_sub_ps(cur, prev));
            const __m128 out = Xz(_mm_sub_ps(m_points[i + 1].m, cur));
            const __m128 nIn = UnkV_NormalizeOr(in, UnkV_Dot3(in, in), zero);
            const __m128 nOut = UnkV_NormalizeOr(out, UnkV_Dot3(out, out), zero);
            result = Min(result, Lane0(UnkV_HSum3(_mm_mul_ps(nIn, nOut))));
        }
        prev = cur;
    }
    return result;
}

// @func 0x008975f0
// INFERRED: length of the path.
float Unk_PathWaypoints::sub_08975f0() const
{
    const I32 numSegments = (I32)GetWaypointCount(this) - 1;
    __m128 length = _mm_setzero_ps();
    __m128 prev = m_points[0].m;
    for (I32 i = 0; i < numSegments; i++) {
        const __m128 cur = m_points[i + 1].m;
        length = _mm_add_ps(length, LengthP(_mm_sub_ps(cur, prev)));
        prev = cur;
    }
    return Lane0(length);
}

// @func 0x008976f0
// INFERRED: length of the path in XZ.
float Unk_PathWaypoints::sub_08976f0() const
{
    const I32 numSegments = (I32)GetWaypointCount(this) - 1;
    __m128 length = _mm_setzero_ps();
    __m128 prev = m_points[0].m;
    for (I32 i = 0; i < numSegments; i++) {
        const __m128 cur = m_points[i + 1].m;
        length = _mm_add_ps(length, LengthXz(_mm_sub_ps(prev, cur)));
        prev = cur;
    }
    return Lane0(length);
}

// @func 0x008977f0
// INFERRED: in XZ (every point takes center's y), finds the segment whose distance interval
// [|a - center|, |b - center|] best brackets `radius`, and where the segment crosses the
// circle of that radius (quadratic in t, discriminant in double precision).  Returns the
// segment index (-1 when none) and writes the crossing point to *pOut (0 when none).
I32 Unk_PathWaypoints::sub_08977f0(const Unk_Vec4& center, Unk_Vec4* pOut, float radius) const
{
    const I32 numSegments = (I32)GetWaypointCount(this) - 1;
    const __m128 c = center.m;
    const float radiusSqr = radius * radius;
    __m128 result = _mm_setzero_ps();
    float best = kFltMax;
    I32 found = -1;
    for (I32 i = 0; i < numSegments; i++) {
        const __m128 a = WithY(m_points[i].m, c);
        const __m128 b = WithY(m_points[i + 1].m, c);
        const __m128 toA = _mm_sub_ps(a, c);
        const float distSqrA = Lane0(UnkV_HSum3(_mm_mul_ps(toA, toA)));
        const float distA = Lane0(UnkV_SafeSqrt(_mm_set1_ps(distSqrA)));
        const float distB = Lane0(Length(_mm_sub_ps(b, c)));
        const float bracket = Clamp(radius, distA, distB);
        if (bracket < best) {
            const __m128 seg = _mm_sub_ps(b, a);
            const float segSqr = Lane0(UnkV_HSum3(_mm_mul_ps(seg, seg)));
            float t = 0.0f;
            if (segSqr >= 1e-16f) {
                const float qb = Lane0(UnkV_HSum3(_mm_mul_ps(toA, seg)));
                const float qb2 = qb + qb;
                const float qc = distSqrA - radiusSqr;
                const float disc = (float)(Sqr(qb2) - 4.0 * segSqr * qc);
                if (disc >= 0.0f) {
                    const float s = Lane0(_mm_sqrt_ss(_mm_set_ss(disc)));   // inline vsqrtss
                    const float inv = Lane0(UnkV_RecipNR(_mm_set1_ps(segSqr + segSqr)));
                    const float t1 = (-qb2 - s) * inv;
                    const float t2 = (s - qb2) * inv;
                    if (t1 >= 0.0f && t2 >= 0.0f)
                        t = Min(t1, t2);
                    else if (t1 >= 0.0f)
                        t = t1;
                    else if (t2 >= 0.0f)
                        t = t2;
                }
            }
            result = _mm_add_ps(a, _mm_mul_ps(seg, _mm_set1_ps(t)));
            best = bracket;
            found = i;
            if (fabsf(best - radius) < kFltMin)
                break;
        }
    }
    if (pOut)
        pOut->m = result;
    return found;
}

// @func 0x00897af0
// INFERRED: copies another waypoint list (empty when pSrc is NULL).
void Unk_PathWaypoints::sub_0897af0(const Unk_PathWaypoints* pSrc)
{
    m_count = 0;
    if (pSrc) {
        m_count = GetWaypointCount(pSrc);
        for (I32 i = 0; i < kMaxCount; i++)
            m_points[i] = pSrc->m_points[i];
    }
}

// @func 0x00897b70
// INFERRED: the point `dist` along the path (the last point when the path is shorter).
Unk_Vec4 Unk_PathWaypoints::sub_0897b70(float dist) const
{
    const U32 count = GetWaypointCount(this);
    __m128 prev = m_points[0].m;
    if (count < 2)
        return Unk_Vec4(prev);
    for (U32 i = 1; i < count; i++) {
        const __m128 cur = m_points[i].m;
        const float seg = Lane0(LengthP(_mm_sub_ps(prev, cur)));
        if (seg >= dist) {
            const float t = Clamp(dist / seg, 0.0f, 1.0f);
            prev = _mm_add_ps(prev, _mm_mul_ps(_mm_sub_ps(cur, prev), _mm_set1_ps(t)));
            break;
        }
        dist -= seg;
        prev = cur;
    }
    return Unk_Vec4(prev);
}

// @func 0x00897cd0
// INFERRED: distance along the path up to p: whole segments are added until p lies beside
// the segment (obtuse at its end) or on its end point, then the distance to p.
float Unk_PathWaypoints::sub_0897cd0(const Unk_Vec4& p) const
{
    const U32 count = GetWaypointCount(this);
    float dist = 0.0f;
    if (count < 2)
        return dist;

    static const float kOnPointSqr = Sqr(0.05f);   // guarded local static (0.0025)
    __m128 prev = m_points[0].m;
    const __m128 pos = p.m;
    for (U32 i = 1; i < count; i++) {
        const __m128 cur = m_points[i].m;
        const __m128 toCur = _mm_sub_ps(pos, cur);
        if (Lane0(UnkV_HSum3(_mm_mul_ps(_mm_sub_ps(pos, prev), toCur))) < 0.0f ||
            Lane0(UnkV_HSum3(_mm_mul_ps(toCur, toCur))) < kOnPointSqr) {
            return dist + Lane0(Length(_mm_sub_ps(prev, pos)));
        }
        dist += Lane0(Length(_mm_sub_ps(prev, cur)));
        prev = cur;
    }
    return dist;
}

// Closest point of segment a-b to p.  UNRESOLVED: for a degenerate segment the image keeps
// the zero vector as the segment's closest point (only the distance is computed).
static inline __m128 ClosestOnSegment(__m128 a, __m128 b, __m128 p, float eps, float* pDist)
{
    const __m128 d = _mm_sub_ps(b, a);
    const __m128 toP = _mm_sub_ps(p, a);
    const float lenSqr = Lane0(UnkV_HSum3(_mm_mul_ps(d, d)));
    __m128 closest = _mm_setzero_ps();
    if (lenSqr < eps) {
        *pDist = Lane0(Length(toP));
    } else {
        float t = Lane0(UnkV_HSum3(_mm_mul_ps(d, toP))) * Lane0(UnkV_RecipNR(_mm_set1_ps(lenSqr)));
        t = Clamp(t, 0.0f, 1.0f);
        const __m128 off = _mm_sub_ps(toP, _mm_mul_ps(d, _mm_set1_ps(t)));
        closest = _mm_sub_ps(p, off);
        *pDist = Lane0(Length(off));
    }
    return closest;
}

// @func 0x00897ef0
// INFERRED: closest point of the path to p, with its distance and segment index.
Unk_Vec4 Unk_PathWaypoints::sub_0897ef0(const Unk_Vec4& p, float* pDist, I32* pIndex) const
{
    Unk_Vec4 result(_mm_setzero_ps());
    const I32 count = GetWaypointCount(this);
    float best = kFltMax;
    I32 bestIndex = 0;
    if (count >= 2) {
        const __m128 pos = p.m;
        __m128 b = m_points[0].m;
        for (I32 i = 0; i < count - 1; i++) {
            const __m128 a = b;
            b = m_points[i + 1].m;
            float dist;
            const __m128 closest = ClosestOnSegment(a, b, pos, kFltEpsilon, &dist);
            if (dist < best) {
                bestIndex = i;
                best = dist;
                result.m = closest;
            }
        }
    }
    if (pDist)
        *pDist = best;
    if (pIndex)
        *pIndex = bestIndex;
    return result;
}

// @func 0x00898160
// INFERRED: as sub_0897ef0 in XZ (every waypoint takes p's y).
Unk_Vec4 Unk_PathWaypoints::sub_0898160(const Unk_Vec4& p, float* pDist, I32* pIndex) const
{
    Unk_Vec4 result(_mm_setzero_ps());
    const I32 count = GetWaypointCount(this);
    float best = kFltMax;
    I32 bestIndex = 0;
    if (count >= 2) {
        const __m128 pos = p.m;
        __m128 b = WithY(m_points[0].m, pos);
        for (I32 i = 0; i < count - 1; i++) {
            const __m128 a = b;
            b = WithY(m_points[i + 1].m, pos);
            float dist;
            const __m128 closest = ClosestOnSegment(a, b, pos, kFltEpsilon, &dist);
            if (dist < best) {
                bestIndex = i;
                best = dist;
                result.m = closest;
            }
        }
    }
    if (pDist)
        *pDist = best;
    if (pIndex)
        *pIndex = bestIndex;
    return result;
}

// x, y and z finite (exponent not all ones).
static inline bool IsFinite(const Unk_Vec4& p)
{
    const __m128 exp = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    const __m128 xyz = _mm_permute_ps(p.m, 0xa4);
    return _mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(xyz, exp), exp)) == 0;
}

// @func 0x008983e0
// Name: Validate [string-evidence: assert function name].
void Unk_PathWaypoints::Validate() const
{
    const U32 count = GetWaypointCount(this);
    RECON_ASSERT(count <= kMaxCount, "count <= kMaxCount", PATH_WAYPOINTS_FILE, "Validate", 0x182);
    const Unk_Vec4* p = m_points;
    for (U32 i = 0; i < count; i++, p++) {
        RECON_ASSERTF(IsFinite(*p), "IsFinite(p)", PATH_WAYPOINTS_FILE, "Validate", 0x187,
                      "Non-finite waypoint at index '%d'", i);
    }
}
