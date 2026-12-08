// Partial reconstruction of TU 1494 (0xc72c20..0xc73462, 2 functions).
// No source-path string is attributed to this TU; file name UNRESOLVED.
//
// What it is: culling tests against a set of planes (a frustum-like object:
// uint32 plane count at +0x00, planes as 16-byte vectors (n.xyz, d) from +0x10;
// a point p is "inside" a plane when dot4(plane, (p,1)) >= 0).
//
//   0xc72c20  axis-aligned box vs plane set (reconstructed below)
//   0xc72e30  sphere (centre xyz, radius w) vs plane set; unrolled paths for
//             exactly 5 and 6 planes and a generic loop for other counts
//             (1586 bytes; not reconstructed, status named)
//
// Both return 0 = outside, 1 = fully inside, -1 = intersecting (INFERRED meaning
// from the arithmetic).  Inside/outside is decided by SIGN BITS (movmskps), so a
// distance of -0.0 counts as negative.  Names UNRESOLVED.

#include <stdint.h>
#include "unk/simd-vec.h"

struct Unk_PlaneSet {
    uint32_t count;      // +0x00
    uint8_t  pad_04[0xc];
    Unk_Vec4 planes[1];  // +0x10, 'count' entries (n.xyz, d)
};

// Four-lane dot product: lane 0 = (m0 + m1) + (m2 + m3), splatted.
static inline __m128 Dot4(__m128 a, __m128 b)
{
    __m128 m = _mm_mul_ps(a, b);
    __m128 t = _mm_add_ps(m, _mm_permute_ps(m, 0x39));
    t = _mm_add_ps(t, _mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(t), 1)));
    return UnkV_Splat0(t);
}

// @func 0x00c72c20
// Box [boxMin, boxMax] vs plane set.  For each plane the eight corners (w = 1)
// are classified: if the largest signed distance is negative the box is outside
// (return 0 at once); the smallest distance over all planes is accumulated from
// 1e9.  Returns 1 when that minimum is non-negative (box inside every plane),
// else -1.  With no planes the result is 1.
int sub_0c72c20(const Unk_PlaneSet *self, const Unk_Vec4 &boxMin, const Unk_Vec4 &boxMax)
{
    __m128 acc = _mm_set1_ps(1.0e9f);
    uint32_t n = self->count;
    if (n != 0) {
        float a0 = _mm_cvtss_f32(boxMin.m), a1 = _mm_cvtss_f32(UnkV_Splat1(boxMin.m)),
              a2 = _mm_cvtss_f32(UnkV_Splat2(boxMin.m));
        float b0 = _mm_cvtss_f32(boxMax.m), b1 = _mm_cvtss_f32(UnkV_Splat1(boxMax.m)),
              b2 = _mm_cvtss_f32(UnkV_Splat2(boxMax.m));
        __m128 c1 = _mm_setr_ps(a0, a1, a2, 1.0f);
        __m128 c2 = _mm_setr_ps(a0, a1, b2, 1.0f);
        __m128 c3 = _mm_setr_ps(a0, b1, a2, 1.0f);
        __m128 c4 = _mm_setr_ps(a0, b1, b2, 1.0f);
        __m128 c5 = _mm_setr_ps(b0, a1, a2, 1.0f);
        __m128 c6 = _mm_setr_ps(b0, a1, b2, 1.0f);
        __m128 c7 = _mm_setr_ps(b0, b1, a2, 1.0f);
        __m128 c8 = _mm_setr_ps(b0, b1, b2, 1.0f);
        for (uint32_t i = 0; i < n; i++) {
            __m128 p = self->planes[i].m;
            __m128 d1 = Dot4(p, c1), d2 = Dot4(p, c2), d3 = Dot4(p, c3), d4 = Dot4(p, c4);
            __m128 d5 = Dot4(p, c5), d6 = Dot4(p, c6), d7 = Dot4(p, c7), d8 = Dot4(p, c8);
            __m128 mx = _mm_max_ps(_mm_max_ps(_mm_max_ps(d1, d2), _mm_max_ps(d3, d4)),
                                   _mm_max_ps(_mm_max_ps(d5, d6), _mm_max_ps(d7, d8)));
            if (_mm_movemask_ps(mx) != 0)
                return 0;
            __m128 mn = _mm_min_ps(_mm_min_ps(_mm_min_ps(d1, d2), _mm_min_ps(d3, d4)),
                                   _mm_min_ps(_mm_min_ps(d5, d6), _mm_min_ps(d7, d8)));
            acc = _mm_min_ps(acc, mn);
        }
    }
    return _mm_movemask_ps(acc) == 0 ? 1 : -1;
}
