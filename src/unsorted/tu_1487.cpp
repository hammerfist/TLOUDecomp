// TU 1487 (0xc6efb0..0xc6f385, 9 functions): Y-axis-aligned cylinder.
//
// No source-path string is attributed to this TU, so it stays in src/unsorted.
// Identity (inferred from the code): an object with a centre vector at +0x00, a
// radius at +0x10 and a half height at +0x14, whose axis is always (0,1,0)
// (constant vectors 0x1198150..0x1198190).  Functions: init from a base/centre/top
// point, set/get bottom and top, bounding sphere, point containment, closest point and
// sphere overlap.  Class and function names are UNRESOLVED.
//
// FLOAT CAVEAT: vrsqrtps is vendor-specific (see unk/simd-vec.h).

#include <math.h>

#include "unk/simd-vec.h"

struct Unk_Cylinder {
    Unk_Vec4 center;   // +0x00
    float radius;      // +0x10
    float halfHeight;  // +0x14
};

static inline __m128 Up() { return _mm_set_ps(0.0f, 0.0f, 1.0f, 0.0f); }

// @func 0x00c6efb0
// Stores |radius| and |halfHeight|, then the centre: anchor == 1 means `p` is the
// bottom (centre = p + up * h), anchor == 2 means `p` is the top (centre = p - up * h),
// anything else means `p` is the centre.  INFERRED meaning of the anchor values.
void sub_0c6efb0(Unk_Cylinder *self, const Unk_Vec4 &p, int anchor, float radius, float halfHeight)
{
    self->radius = fabsf(radius);
    float h = fabsf(halfHeight);
    self->halfHeight = h;
    switch (anchor) {
    case 1:
        self->center.m = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(h), Up()), p.m);
        break;
    case 2:
        self->center.m = _mm_sub_ps(p.m, _mm_mul_ps(_mm_set1_ps(h), Up()));
        break;
    default:
        self->center.m = p.m;
        break;
    }
}

// @func 0x00c6f010
// Places the bottom at p: centre = up * halfHeight + p.
void sub_0c6f010(Unk_Cylinder *self, const Unk_Vec4 &p)
{
    self->center.m = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(self->halfHeight), Up()), p.m);
}

// @func 0x00c6f030
// Places the top at p: centre = p - up * halfHeight.
void sub_0c6f030(Unk_Cylinder *self, const Unk_Vec4 &p)
{
    const __m128 offset = _mm_mul_ps(_mm_set1_ps(self->halfHeight), Up());
    self->center.m = _mm_sub_ps(p.m, offset);
}

// @func 0x00c6f050
// Bottom point: centre - up * halfHeight.
Unk_Vec4 sub_0c6f050(const Unk_Cylinder &c)
{
    const __m128 offset = _mm_mul_ps(_mm_set1_ps(c.halfHeight), Up());
    return Unk_Vec4(_mm_sub_ps(c.center.m, offset));
}

// @func 0x00c6f070
// Top point: up * halfHeight + centre.
Unk_Vec4 sub_0c6f070(const Unk_Cylinder &c)
{
    return Unk_Vec4(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(c.halfHeight), Up()), c.center.m));
}

// @func 0x00c6f090
// Bounding sphere: (centre.xyz, sqrt(radius^2 + halfHeight^2)).
Unk_Vec4 sub_0c6f090(const Unk_Cylinder &c)
{
    __m128 r = _mm_set1_ps(c.radius);
    __m128 h = _mm_set1_ps(c.halfHeight);
    __m128 len = UnkV_SafeSqrt(_mm_add_ps(_mm_mul_ps(r, r), _mm_mul_ps(h, h)));
    return Unk_Vec4(_mm_blend_ps(len, c.center.m, 7));
}

static inline bool Contains(const Unk_Cylinder &c, __m128 p)
{
    __m128 d = _mm_sub_ps(p, c.center.m);
    float r = c.radius;
    float dy = _mm_cvtss_f32(UnkV_Abs(UnkV_Splat1(d)));
    __m128 sq = _mm_mul_ps(d, d);
    float horiz = _mm_cvtss_f32(_mm_add_ps(UnkV_Splat0(sq), UnkV_Splat2(sq)));
    return (c.halfHeight >= dy) & (r * r >= horiz);
}

// @func 0x00c6f100
// Point containment: |dy| <= halfHeight and dx^2 + dz^2 <= radius^2 (NaN fails).
bool sub_0c6f100(const Unk_Cylinder &c, const Unk_Vec4 &p)
{
    return Contains(c, p.m);
}

static inline __m128 ClosestPoint(const Unk_Cylinder &c, __m128 p)
{
    __m128 center = c.center.m;
    __m128 d = _mm_sub_ps(p, center);
    __m128 h = _mm_set1_ps(c.halfHeight);
    __m128 y = _mm_max_ps(_mm_min_ps(UnkV_Splat1(d), h), _mm_sub_ps(_mm_setzero_ps(), h));
    __m128 xz = _mm_mul_ps(d, _mm_set_ps(0.0f, 1.0f, 0.0f, 1.0f));
    __m128 n = UnkV_Dot3(xz, xz);
    __m128 rs = UnkV_RsqrtNR(n);
    __m128 len = _mm_and_ps(_mm_mul_ps(n, rs), _mm_cmple_ps(_mm_set1_ps(1.17549435e-38f), n));
    __m128 r = _mm_set1_ps(c.radius);
    if (UnkV_AllTrue(_mm_cmplt_ps(r, len))) {
        __m128 dir = _mm_blendv_ps(_mm_setzero_ps(), _mm_mul_ps(xz, rs),
                                   _mm_cmplt_ps(_mm_set1_ps(1e-30f), n));
        xz = _mm_mul_ps(r, dir);
    }
    return _mm_add_ps(_mm_mul_ps(y, _mm_set_ps(1.0f, 0.0f, 1.0f, 0.0f)), _mm_add_ps(center, xz));
}

// @func 0x00c6f150
// Closest point of the solid cylinder to p: dy clamped to +/-halfHeight, horizontal
// offset clamped to the radius.  The clamped dy is also added to w (constant
// (0,1,0,1), verified).
Unk_Vec4 sub_0c6f150(const Unk_Cylinder &c, const Unk_Vec4 &p)
{
    return Unk_Vec4(ClosestPoint(c, p.m));
}

// @func 0x00c6f230
// Sphere (centre xyz, radius w) overlap: true when the centre is inside, otherwise
// when the squared distance to the closest point is <= radius^2.
bool sub_0c6f230(const Unk_Cylinder &c, const Unk_Vec4 &sphere)
{
    __m128 s = sphere.m;
    if (Contains(c, s))
        return true;
    __m128 diff = _mm_sub_ps(s, ClosestPoint(c, s));
    __m128 r2 = UnkV_Splat3(_mm_mul_ps(s, s));
    return UnkV_AllTrue(_mm_cmple_ps(UnkV_Dot3(diff, diff), r2));
}
