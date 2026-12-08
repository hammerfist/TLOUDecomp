// TU 1483 (0xc6d560..0xc6ddc9, 8 functions): axis-aligned bounding box routines.
//
// No source-path string is attributed to this TU, so it stays in src/unsorted.
// Identity (inferred from the code): every function takes a 32-byte object made of
// two 16-byte vectors, read as {min, max} (min at +0x00, max at +0x10): validity
// test, point clamp, ray/segment slab tests, segment clipping, segment overlap
// (separating axis test) and a split along one axis.  The class name and the
// original function names are UNRESOLVED; all names here are placeholders.
//
// Each function keeps its own 16-byte constant pool entries in .rodata
// (0x1197c20..0x1197d10), consistent with per-function constant emission.
//
// FLOAT CAVEAT: functions using UnkV_RecipNR / UnkV_RsqrtNR depend on vrcpps /
// vrsqrtps, which are vendor-specific approximations (see unk/simd-vec.h).

#include "unk/simd-vec.h"

// INFERRED layout: {min, max}.
struct Unk_Aabb {
    Unk_Vec4 min; // +0x00
    Unk_Vec4 max; // +0x10
};

static inline bool NotFiniteAny(__m128 splat)
{
    const __m128 inf = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    return _mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(splat, inf), inf)) != 0;
}

// @func 0x00c6d560
// Box is valid when all six x/y/z bounds are finite (exponent not all ones) and
// max - min has a clear sign bit on each axis (so -0.0 and NaN fail).  w is ignored.
bool sub_0c6d560(const Unk_Aabb &box)
{
    __m128 lo = box.min.m;
    if (NotFiniteAny(UnkV_Splat0(lo)))
        return false;
    __m128 hi = box.max.m;
    if (NotFiniteAny(UnkV_Splat0(hi)))
        return false;
    __m128 ext = _mm_sub_ps(hi, lo);
    if (_mm_movemask_ps(UnkV_Splat0(ext)) != 0)
        return false;
    if (NotFiniteAny(UnkV_Splat1(lo)) || NotFiniteAny(UnkV_Splat1(hi)))
        return false;
    if (_mm_movemask_ps(UnkV_Splat1(ext)) != 0)
        return false;
    if (NotFiniteAny(UnkV_Splat2(lo)) || NotFiniteAny(UnkV_Splat2(hi)))
        return false;
    return _mm_movemask_ps(UnkV_Splat2(ext)) == 0;
}

// Clamp one splatted coordinate: c < lo -> lo, then hi < c -> hi (NaN passes through).
static inline __m128 ClampSplat(__m128 c, __m128 lo, __m128 hi)
{
    c = UnkV_Select(_mm_cmplt_ps(c, lo), lo, c);
    return UnkV_Select(_mm_cmplt_ps(hi, c), hi, c);
}

// @func 0x00c6d670
// Clamps *p into the box in place.  The result is assembled with two unpckhps,
// so the stored w component is the clamped y (verified: (x, y, z, y)).
void sub_0c6d670(const Unk_Aabb &box, Unk_Vec4 *p)
{
    __m128 v = p->m;
    __m128 lo = box.min.m;
    __m128 hi = box.max.m;
    __m128 x = ClampSplat(UnkV_Splat0(v), UnkV_Splat0(lo), UnkV_Splat0(hi));
    __m128 z = ClampSplat(UnkV_Splat2(v), UnkV_Splat2(lo), UnkV_Splat2(hi));
    __m128 y = ClampSplat(UnkV_Splat1(v), UnkV_Splat1(lo), UnkV_Splat1(hi));
    p->m = _mm_unpackhi_ps(_mm_unpackhi_ps(x, z), y);
}

// Per-axis slab parameters of the segment start->end: t0 for the min planes, t1 for
// the max planes, with the reciprocal of a zero delta replaced by FLT_MAX.
static inline void SlabT(const Unk_Aabb &box, __m128 start, __m128 end, __m128 *tNear, __m128 *tFar)
{
    __m128 d = _mm_sub_ps(end, start);
    __m128 inv = UnkV_RecipNR(d);
    __m128 isZero = _mm_cmpeq_ps(d, _mm_setzero_ps());
    inv = UnkV_Select(isZero, _mm_set1_ps(3.40282347e+38f), inv);
    __m128 t0 = _mm_mul_ps(_mm_sub_ps(box.min.m, start), inv);
    __m128 t1 = _mm_mul_ps(_mm_sub_ps(box.max.m, start), inv);
    __m128 pos = _mm_cmple_ps(_mm_setzero_ps(), inv);
    *tNear = UnkV_Select(pos, t0, t1);
    *tFar = UnkV_Select(pos, t1, t0);
}

// @func 0x00c6d730
// Writes the per-axis entry and exit parameters of the segment start->end against the
// three slabs of the box (no reduction across axes).
void sub_0c6d730(const Unk_Aabb &box, const Unk_Vec4 &start, const Unk_Vec4 &end,
                 Unk_Vec4 *tNear, Unk_Vec4 *tFar)
{
    __m128 n, f;
    SlabT(box, start.m, end.m, &n, &f);
    tNear->m = n;
    tFar->m = f;
}

// @func 0x00c6d7c0
// Clips the segment *start..*end to the box in place.  Nothing is written when the
// segment misses the box.  Otherwise start moves to tEnter (when tEnter >= 0) and end
// becomes newStart + tExit * (end - newStart) (when tExit <= 1).
// UNRESOLVED: tExit is relative to the ORIGINAL segment but is applied to the already
// moved start, so the clipped end is wrong whenever both ends move.  Reproduced as is.
void sub_0c6d7c0(const Unk_Aabb &box, Unk_Vec4 *start, Unk_Vec4 *end)
{
    __m128 s = start->m;
    __m128 d = _mm_sub_ps(end->m, s);
    __m128 n, f;
    SlabT(box, s, end->m, &n, &f);
    __m128 tEnter = _mm_max_ps(UnkV_Splat0(n), _mm_max_ps(UnkV_Splat1(n), UnkV_Splat2(n)));
    __m128 tExit = _mm_min_ps(UnkV_Splat0(f), _mm_min_ps(UnkV_Splat1(f), UnkV_Splat2(f)));
    if (!UnkV_AllTrue(_mm_cmple_ps(tEnter, tExit)))
        return;
    if (!UnkV_AllTrue(_mm_cmplt_ps(tEnter, _mm_setzero_ps())))
        s = _mm_add_ps(s, _mm_mul_ps(d, tEnter));
    start->m = s;
    __m128 e = end->m;
    if (!UnkV_AllTrue(_mm_cmplt_ps(_mm_set1_ps(1.0f), tExit)))
        e = _mm_add_ps(s, _mm_mul_ps(tExit, _mm_sub_ps(e, s)));
    end->m = e;
}

// @func 0x00c6d8c0
// Ray-cast parameter of the segment start->end against the box: max(tEnter, 0)
// splatted when the segment hits (tEnter <= tExit and tEnter <= 1), else -1 splatted.
Unk_Vec4 sub_0c6d8c0(const Unk_Aabb &box, const Unk_Vec4 &start, const Unk_Vec4 &end)
{
    __m128 n, f;
    SlabT(box, start.m, end.m, &n, &f);
    __m128 tExit = _mm_min_ps(UnkV_Splat0(f), _mm_min_ps(UnkV_Splat1(f), UnkV_Splat2(f)));
    __m128 tEnter = _mm_max_ps(UnkV_Splat0(n), _mm_max_ps(UnkV_Splat1(n), UnkV_Splat2(n)));
    if (UnkV_AllTrue(_mm_cmple_ps(tEnter, tExit)) &&
        UnkV_AllTrue(_mm_cmple_ps(tEnter, _mm_set1_ps(1.0f))))
        return Unk_Vec4(_mm_max_ps(tEnter, _mm_setzero_ps()));
    return Unk_Vec4(_mm_set1_ps(-1.0f));
}

// @func 0x00c6d9b0
// Segment a->b versus box overlap by the separating axis test: the three box axes,
// then the three cross products of the segment direction with the box axes.
// Direction = (b - a) / |b - a| with an un-guarded reciprocal (a zero-length segment
// gives inf/NaN and the comparisons then decide).
bool sub_0c6d9b0(const Unk_Aabb &box, const Unk_Vec4 &a, const Unk_Vec4 &b)
{
    __m128 start = a.m;
    __m128 d = _mm_sub_ps(b.m, start);
    __m128 len = UnkV_SafeSqrt(UnkV_Dot3(d, d));
    __m128 dir = _mm_mul_ps(d, UnkV_RecipNR(len));
    __m128 halfLen = _mm_mul_ps(len, _mm_set1_ps(0.5f));
    __m128 mid = _mm_add_ps(start, _mm_mul_ps(halfLen, dir));
    __m128 ext = _mm_mul_ps(_mm_sub_ps(box.max.m, box.min.m), _mm_set1_ps(0.5f));
    __m128 ctr = _mm_mul_ps(_mm_add_ps(box.max.m, box.min.m), _mm_set1_ps(0.5f));
    __m128 c = _mm_sub_ps(ctr, mid);

    __m128 dx = UnkV_Splat0(dir), ex = UnkV_Splat0(ext), cx = UnkV_Splat0(c);
    __m128 adx = UnkV_Abs(dx);
    if (UnkV_AllTrue(_mm_cmplt_ps(_mm_add_ps(ex, _mm_mul_ps(halfLen, adx)), UnkV_Abs(cx))))
        return false;
    __m128 dy = UnkV_Splat1(dir), ey = UnkV_Splat1(ext), cy = UnkV_Splat1(c);
    __m128 ady = UnkV_Abs(dy);
    if (UnkV_AllTrue(_mm_cmplt_ps(_mm_add_ps(ey, _mm_mul_ps(halfLen, ady)), UnkV_Abs(cy))))
        return false;
    __m128 cz = UnkV_Splat2(c), dz = UnkV_Splat2(dir), ez = UnkV_Splat2(ext);
    __m128 adz = UnkV_Abs(dz);
    if (UnkV_AllTrue(_mm_cmplt_ps(_mm_add_ps(ez, _mm_mul_ps(halfLen, adz)), UnkV_Abs(cz))))
        return false;

    __m128 r = _mm_add_ps(_mm_mul_ps(ey, adz), _mm_mul_ps(ez, ady));
    __m128 s = UnkV_Abs(_mm_sub_ps(_mm_mul_ps(dz, cy), _mm_mul_ps(dy, cz)));
    if (UnkV_AllTrue(_mm_cmplt_ps(r, s)))
        return false;
    r = _mm_add_ps(_mm_mul_ps(ex, adz), _mm_mul_ps(ez, adx));
    s = UnkV_Abs(_mm_sub_ps(_mm_mul_ps(dx, cz), _mm_mul_ps(dz, cx)));
    if (UnkV_AllTrue(_mm_cmplt_ps(r, s)))
        return false;
    r = _mm_add_ps(_mm_mul_ps(ex, ady), _mm_mul_ps(ey, adx));
    s = UnkV_Abs(_mm_sub_ps(_mm_mul_ps(dy, cx), _mm_mul_ps(dx, cy)));
    return !UnkV_AllTrue(_mm_cmplt_ps(r, s));
}

// @func 0x00c6dbb0
// Slab test without the zero-delta guard of SlabT: a reciprocal that is inf/NaN is
// replaced by 1e19 instead.  Writes tEnter = max over x/y/z of min(t0,t1) and
// tExit = min over x/y/z of max(t0,t1) (both splatted) and returns tEnter <= tExit.
// tEnter is re-read from memory for the comparison (verified), so the outputs may alias.
bool sub_0c6dbb0(const Unk_Aabb &box, const Unk_Vec4 &start, const Unk_Vec4 &end,
                 Unk_Vec4 *tEnter, Unk_Vec4 *tExit)
{
    __m128 s = start.m;
    __m128 inv = UnkV_RecipNR(_mm_sub_ps(end.m, s));
    const __m128 inf = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    __m128 bad = _mm_cmpeq_ps(_mm_and_ps(inv, inf), inf);
    inv = UnkV_Select(bad, _mm_set1_ps(1e19f), inv);
    __m128 t0 = _mm_mul_ps(_mm_sub_ps(box.min.m, s), inv);
    __m128 t1 = _mm_mul_ps(_mm_sub_ps(box.max.m, s), inv);
    __m128 lo = _mm_min_ps(t0, t1);
    __m128 hi = _mm_max_ps(t0, t1);
    tEnter->m = _mm_max_ps(_mm_max_ps(UnkV_Splat0(lo), UnkV_Splat1(lo)), UnkV_Splat2(lo));
    __m128 x = _mm_min_ps(_mm_min_ps(UnkV_Splat0(hi), UnkV_Splat1(hi)), UnkV_Splat2(hi));
    tExit->m = x;
    return UnkV_AllTrue(_mm_cmple_ps(tEnter->m, x));
}

static inline __m128 SplatAxis(__m128 v, int axis)
{
    switch (axis) {
    case 0: return UnkV_Splat0(v);
    case 1: return UnkV_Splat1(v);
    case 2: return UnkV_Splat2(v);
    default: return UnkV_Splat3(v);
    }
}

static inline float ElemAxis(const Unk_Vec4 &v, int axis)
{
    const float *f = (const float *)&v.m;
    switch (axis) {
    case 0: return f[0];
    case 1: return f[1];
    case 2: return f[2];
    default: return f[3];
    }
}

static inline __m128 BlendAxis(__m128 v, __m128 src, int axis)
{
    switch (axis) {
    case 0: return _mm_blend_ps(v, src, 1);
    case 1: return _mm_blend_ps(v, src, 2);
    case 2: return _mm_blend_ps(v, src, 4);
    default: return _mm_blend_ps(v, src, 8);
    }
}

// @func 0x00c6dc70
// Splits the box at point[axis] into a lower half (*lo, max[axis] = point[axis]) and an
// upper half (*hi, min[axis] = point[axis]).  Fails (returns false, writes nothing)
// unless min[axis] - eps <= point <= max[axis] + eps holds in all four lanes.
// axis 0/1/2 select x/y/z; any other value selects w (verified switch default).
bool sub_0c6dc70(const Unk_Aabb &box, int axis, const Unk_Vec4 &point, Unk_Aabb *lo,
                 Unk_Aabb *hi, const Unk_Vec4 &eps)
{
    __m128 lower = box.min.m;
    __m128 e = eps.m;
    __m128 p = point.m;
    if (!UnkV_AllTrue(_mm_cmple_ps(_mm_sub_ps(SplatAxis(lower, axis), e), p)))
        return false;
    __m128 upper = _mm_set1_ps(ElemAxis(box.max, axis));
    if (!UnkV_AllTrue(_mm_cmple_ps(p, _mm_add_ps(upper, e))))
        return false;
    *lo = box;
    lo->max.m = BlendAxis(lo->max.m, p, axis);
    *hi = box;
    hi->min.m = BlendAxis(hi->min.m, p, axis);
    return true;
}
