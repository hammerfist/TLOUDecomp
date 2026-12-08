// TU 1498 (0xc73f30..0xc741ef, 2 functions): transformed (oriented) box corners.
//
// No source-path string is attributed to this TU, so it stays in src/unsorted.
// Identity (inferred from the code): an object holding a local AABB {min, max}
// at +0x00/+0x10 followed by a 4x4 row-vector transform at +0x20..+0x5f
// (rows 0-2 scaled by x, y, z, row 3 added as translation).  One function returns
// the world-space AABB of the eight transformed corners, the other writes the eight
// corners.  The object type and function names are UNRESOLVED.
//
// Corner order (both functions): (min,min,min) (min,max,min) (max,max,min)
// (max,min,min) (min,min,max) (min,max,max) (max,max,max) (max,min,max), written
// as (x,y,z) choices of the min/max components.  Each corner is
// row3 + (z*row2 + (x*row0 + y*row1)).

#include "unk/simd-vec.h"

// INFERRED layout.
struct Unk_XformBox {
    Unk_Vec4 min;     // +0x00
    Unk_Vec4 max;     // +0x10
    Unk_Vec4 row[4];  // +0x20 .. +0x5f
};

struct Unk_Aabb1498 {
    Unk_Vec4 min;     // +0x00
    Unk_Vec4 max;     // +0x10
};

static inline __m128 Corner(const Unk_XformBox &b, __m128 xs, __m128 ys, __m128 zs)
{
    __m128 xy = _mm_add_ps(_mm_mul_ps(b.row[0].m, xs), _mm_mul_ps(ys, b.row[1].m));
    return _mm_add_ps(b.row[3].m, _mm_add_ps(_mm_mul_ps(zs, b.row[2].m), xy));
}

// @func 0x00c73f30
// World AABB of the transformed box: min/max over the eight corners, starting
// from (FLT_MAX, -FLT_MAX) (0x1198ca0 / 0x1198cb0).  All four lanes are reduced,
// so the w lane is the min/max of row3.w + ... as well.
Unk_Aabb1498 sub_0c73f30(const Unk_XformBox &b)
{
    const __m128 lo = b.min.m, hi = b.max.m;
    const __m128 x0 = UnkV_Splat0(lo), x1 = UnkV_Splat0(hi);
    const __m128 y0 = UnkV_Splat1(lo), y1 = UnkV_Splat1(hi);
    const __m128 z0 = UnkV_Splat2(lo), z1 = UnkV_Splat2(hi);

    const __m128 c[8] = {
        Corner(b, x0, y0, z0), Corner(b, x0, y1, z0), Corner(b, x1, y1, z0), Corner(b, x1, y0, z0),
        Corner(b, x0, y0, z1), Corner(b, x0, y1, z1), Corner(b, x1, y1, z1), Corner(b, x1, y0, z1),
    };
    __m128 mn = _mm_set1_ps(3.40282347e+38f);
    __m128 mx = _mm_set1_ps(-3.40282347e+38f);
    for (int i = 0; i < 8; ++i) {
        mn = _mm_min_ps(mn, c[i]);
        mx = _mm_max_ps(mx, c[i]);
    }
    Unk_Aabb1498 r;
    r.min = Unk_Vec4(mn);
    r.max = Unk_Vec4(mx);
    return r;
}

// @func 0x00c74040
// Writes the eight transformed corners to out[0..7] in the order given above.
// No callers in the image (dead or reached through data not yet found).
void sub_0c74040(const Unk_XformBox &b, Unk_Vec4 *out)
{
    const __m128 lo = b.min.m, hi = b.max.m;
    const __m128 x0 = UnkV_Splat0(lo), x1 = UnkV_Splat0(hi);
    const __m128 y0 = UnkV_Splat1(lo), y1 = UnkV_Splat1(hi);
    const __m128 z0 = UnkV_Splat2(lo), z1 = UnkV_Splat2(hi);

    out[0] = Unk_Vec4(Corner(b, x0, y0, z0));
    out[1] = Unk_Vec4(Corner(b, x0, y1, z0));
    out[2] = Unk_Vec4(Corner(b, x1, y1, z0));
    out[3] = Unk_Vec4(Corner(b, x1, y0, z0));
    out[4] = Unk_Vec4(Corner(b, x0, y0, z1));
    out[5] = Unk_Vec4(Corner(b, x0, y1, z1));
    out[6] = Unk_Vec4(Corner(b, x1, y1, z1));
    out[7] = Unk_Vec4(Corner(b, x1, y0, z1));
}
