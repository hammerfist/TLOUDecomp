// TU 1484 (0xc6ddd0..0xc6e0ab, 2 functions): 4x4 matrix helpers.
//
// No source-path string is attributed to this TU, so it stays in src/unsorted.
// Identity (inferred): a matrix NaN check and an orthonormal-basis builder that
// returns a 4x4 matrix with rows (axis0, axis1, axis2, (0,0,0,1)).  The class and
// function names are UNRESOLVED.  Constant pool 0x1197d20..0x1197db0.
//
// FLOAT CAVEAT: vrsqrtps is vendor-specific (see unk/simd-vec.h).

#include "unk/simd-vec.h"

// @func 0x00c6ddd0
// Sums the four rows, sets w of the sum to 1 and returns false when the four-lane
// dot product of the sum with itself is NaN.  Only NaNs (and inf - inf cancellations)
// are detected; a single infinity passes.
bool sub_0c6ddd0(const Unk_Mat44 &m)
{
    __m128 s = _mm_add_ps(_mm_add_ps(_mm_add_ps(m.row[0].m, m.row[1].m), m.row[2].m), m.row[3].m);
    s = _mm_blend_ps(s, _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f), 8);
    float d = _mm_cvtss_f32(UnkV_Dot4(s, s));
    return d == d;
}

static inline __m128 Normalized(__m128 v, __m128 fallback)
{
    return UnkV_NormalizeOr(v, UnkV_Dot3(v, v), fallback);
}

// Cross-product shapes exactly as computed (lane 3 is junk and is cleared later).
// CrossA(p, q) = perm9(p.yzx * q - p * q.yzx) = cross(q, p)
static inline __m128 CrossA(__m128 p, __m128 q)
{
    __m128 v = _mm_sub_ps(_mm_mul_ps(_mm_permute_ps(p, 9), q), _mm_mul_ps(p, _mm_permute_ps(q, 9)));
    return _mm_permute_ps(v, 9);
}
// CrossB(p, q) = perm9(p * q.yzx - p.yzx * q) = cross(p, q)
static inline __m128 CrossB(__m128 p, __m128 q)
{
    __m128 v = _mm_sub_ps(_mm_mul_ps(p, _mm_permute_ps(q, 9)), _mm_mul_ps(_mm_permute_ps(p, 9), q));
    return _mm_permute_ps(v, 9);
}

static inline __m128 NormalizedNoGuard(__m128 v)
{
    return _mm_mul_ps(v, UnkV_RsqrtNR(UnkV_Dot3(v, v)));
}

// @func 0x00c6de10
// Builds an orthonormal basis from two directions a and b (each normalised, with
// fallbacks (0,1,0) and (0,0,1) for near-zero input):
//   row0 = normalize(cross(b, a)), falling back to (0,1,0) when |a.x| >= 0.999 and
//          to (1,0,0) otherwise if the cross product is near zero;
//   keepA (flag true):  row1 = normalize(cross(a, row0)), row2 = a;
//   keepA (flag false): row1 = b, row2 = normalize(cross(row0, b)).
// Rows 0-2 get w = 0, row 3 is (0,0,0,1).
// INFERRED: the flag chooses which of the two inputs is kept exactly.
Unk_Mat44 sub_0c6de10(const Unk_Vec4 &a, const Unk_Vec4 &b, bool keepA)
{
    __m128 A = Normalized(a.m, _mm_set_ps(0.0f, 0.0f, 1.0f, 0.0f));
    __m128 B = Normalized(b.m, _mm_set_ps(0.0f, 1.0f, 0.0f, 0.0f));
    __m128 fallback = _mm_set_ps(0.0f, 0.0f, 1.0f, 0.0f);
    __m128 ax = UnkV_Abs(UnkV_Dot3(A, _mm_set_ss(1.0f)));
    if (!UnkV_AllTrue(_mm_cmple_ps(_mm_set1_ps(0.999f), ax)))
        fallback = _mm_set_ss(1.0f);
    __m128 r0 = Normalized(CrossA(A, B), fallback);
    __m128 r1, r2;
    if (keepA) {
        r1 = NormalizedNoGuard(CrossB(A, r0));
        r2 = A;
    } else {
        r1 = B;
        r2 = NormalizedNoGuard(CrossA(B, r0));
    }
    const __m128 noW = _mm_castsi128_ps(_mm_set_epi32(0, -1, -1, -1));
    Unk_Mat44 out;
    out.row[0].m = _mm_and_ps(r0, noW);
    out.row[1].m = _mm_and_ps(r1, noW);
    out.row[2].m = _mm_and_ps(r2, noW);
    out.row[3].m = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
    return out;
}
