// TU 1499 (0xc741f0..0xc754b2, 9 functions): bounding spheres.
//
// No source-path string is attributed to this TU, so it stays in src/unsorted.
// Identity (inferred from the code): a sphere stored in one 16-byte vector,
// center in x/y/z and radius in w.  Functions: grow to include a point, sphere
// from two points, grow to include another sphere, sphere/sphere overlap,
// sphere/segment test, Ritter-style bounding sphere of a point array,
// segment clipping against a sphere and a ray/sphere quadratic.  Class and
// function names are UNRESOLVED.
//
// Scalars: sub_0c75380 reads its radius and writes its two roots as full 16-byte
// vectors (the value is splatted), i.e. the original passes a SIMD scalar type by
// reference.  Unk_Vec4 stands in for it.
//
// FLOAT CAVEAT: vrcpps / vrsqrtps based helpers (unk/simd-vec.h).

#include "unk/simd-vec.h"

static inline float Lane0(__m128 v) { return _mm_cvtss_f32(v); }

// Grow sphere *s (center xyz, radius w) so that it contains point `p` (w of p
// ignored: replaced by 0 before the subtraction).  *s is written only when it
// changes.  Inlined from sub_0c741f0 into sub_0c74d70.
static inline void GrowToPoint(__m128 *s, __m128 p)
{
    const __m128 c = *s;
    const __m128 d = _mm_sub_ps(_mm_blend_ps(p, _mm_setzero_ps(), 8), c);
    const float dist2 = Lane0(UnkV_HSum3(_mm_mul_ps(d, d)));
    const float r = Lane0(UnkV_Splat3(c));
    if (!(dist2 > r * r))
        return;
    const float dist = Lane0(_mm_sqrt_ss(_mm_set_ss(dist2)));
    __m128 dir = _mm_mul_ps(d, UnkV_RecipNR(_mm_set1_ps(dist)));
    dir = _mm_mul_ps(dir, _mm_set1_ps(0.5f));
    const __m128 nc = _mm_add_ps(c, _mm_mul_ps(_mm_set1_ps(dist - r), dir));
    const float newR = (r + dist) * 0.5f;
    *s = _mm_blend_ps(nc, _mm_set1_ps(newR), 8);
}

// @func 0x00c741f0
// Grows *s to contain p: when |p - c| > r the new radius is (r + |p - c|) / 2 and
// the center moves by (|p - c| - r) / 2 towards p.  Unchanged otherwise.
void sub_0c741f0(Unk_Vec4 *s, const Unk_Vec4 &p)
{
    GrowToPoint(&s->m, p.m);
}

// @func 0x00c742a0
// Initialises *self as the sphere through two points: center (a + b) / 2 (w of
// both replaced by 0 first), radius |b - a| / 2 (rsqrt-refined length, 0 below
// FLT_MIN).  Never writes rax: modelled as an initialiser of *self.
void sub_0c742a0(Unk_Vec4 *self, const Unk_Vec4 &a, const Unk_Vec4 &b)
{
    const __m128 zero = _mm_setzero_ps();
    const __m128 half = _mm_set1_ps(0.5f);
    const __m128 c = _mm_mul_ps(_mm_add_ps(_mm_blend_ps(a.m, zero, 8), _mm_blend_ps(b.m, zero, 8)), half);
    const __m128 d = _mm_sub_ps(b.m, a.m);
    const __m128 len = UnkV_SafeSqrt(UnkV_Dot3(d, d));
    self->m = _mm_blend_ps(c, _mm_mul_ps(len, half), 8);
}

// @func 0x00c74340
// Grows *s towards sphere o.  The trigger is |d|^2 + ro^2 > rs^2 (d = o.c - s.c),
// not an exact containment test.  New radius (ro + (rs + |d|)) / 2, center moved by
// ((ro + |d|) - rs) / 2 along d / |d|.
void sub_0c74340(Unk_Vec4 *s, const Unk_Vec4 &o)
{
    const __m128 c = s->m;
    const __m128 d = _mm_sub_ps(o.m, c);
    const float ro = Lane0(UnkV_Splat3(o.m));
    const float dist2 = Lane0(UnkV_HSum3(_mm_mul_ps(d, d)));
    const float rs = Lane0(UnkV_Splat3(c));
    if (!(ro * ro + dist2 > rs * rs))
        return;
    const float dist = Lane0(_mm_sqrt_ss(_mm_set_ss(dist2)));
    __m128 dir = _mm_mul_ps(d, UnkV_RecipNR(_mm_set1_ps(dist)));
    dir = _mm_mul_ps(dir, _mm_set1_ps(0.5f));
    const float shift = (ro + dist) - rs;
    const float newR = (ro + (rs + dist)) * 0.5f;
    const __m128 nc = _mm_add_ps(c, _mm_mul_ps(_mm_set1_ps(shift), dir));
    s->m = _mm_blend_ps(nc, _mm_set1_ps(newR), 8);
}

// @func 0x00c743f0
// Sphere/sphere overlap: |b.c - a.c|^2 < (a.r + b.r)^2 (strict).
bool sub_0c743f0(const Unk_Vec4 &a, const Unk_Vec4 &b)
{
    const __m128 d = _mm_sub_ps(b.m, a.m);
    const __m128 sum = _mm_add_ps(a.m, b.m);
    const __m128 rr = UnkV_Splat3(_mm_mul_ps(sum, sum));
    return UnkV_AllTrue(_mm_cmplt_ps(UnkV_Dot3(d, d), rr));
}

// @func 0x00c74440
// Sphere/segment test: closest point of segment p0..p1 to the center, parameter
// t = ((c - p0).seg) / max(|seg|^2, FLT_MIN) clamped to [0, 1] (rcp Newton step),
// then |c - closest|^2 < r^2 (strict).
bool sub_0c74440(const Unk_Vec4 &s, const Unk_Vec4 &p0, const Unk_Vec4 &p1)
{
    const __m128 seg = _mm_sub_ps(p1.m, p0.m);
    const __m128 len2 = _mm_max_ps(UnkV_Dot3(seg, seg), _mm_set1_ps(1.17549435e-38f));
    const __m128 proj = UnkV_Dot3(_mm_sub_ps(s.m, p0.m), seg);
    __m128 t = _mm_mul_ps(proj, UnkV_RecipNR(len2));
    t = _mm_min_ps(t, _mm_set1_ps(1.0f));
    t = _mm_max_ps(t, _mm_setzero_ps());
    const __m128 d = _mm_sub_ps(s.m, _mm_add_ps(p0.m, _mm_mul_ps(seg, t)));
    const __m128 rr = UnkV_Splat3(_mm_mul_ps(s.m, s.m));
    return UnkV_AllTrue(_mm_cmplt_ps(UnkV_Dot3(d, d), rr));
}

// Helpers for sub_0c74510 (recon-mem).  yzx swizzle (vpermilps 0x09) and the
// cross product in the form the image uses: (a * b.yzx - a.yzx * b).yzx.
static inline __m128 SwizzleYZX(__m128 v) { return _mm_permute_ps(v, 0x09); }
static inline __m128 Cross3(__m128 a, __m128 b)
{
    return SwizzleYZX(_mm_sub_ps(_mm_mul_ps(a, SwizzleYZX(b)), _mm_mul_ps(SwizzleYZX(a), b)));
}
// (v.xyz, 1)
static inline __m128 WithW1(__m128 v)
{
    return _mm_blend_ps(v, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
}

// @func 0x00c74510
// Sphere (centre xyz, radius w) vs triangle a, b, c.  No callers in the image.
//  1. true when the nearest vertex is strictly inside (r^2 > |v - c|^2; ties pick
//     the lower index; vertex selection by strict '>' compares).
//  2. Separating plane through the sphere surface towards that vertex,
//     n = normalize(v - c) (rsqrt Newton step, no zero-length guard),
//     plane = (n, -(r + n.c)); false when all three vertices are strictly in front.
//  3. Triangle normal N = cross(b - a, c - a) / |..| (sqrtss + rcp Newton step).
//     When |cross|^2 <= FLT_MIN (degenerate): edge tests ab || bc || ca.
//  4. Centre projected onto the triangle plane, P = c - N * dot((c,1), plane);
//     edge functions u (bc), v (ca), w (ab) = N . cross(..).  If all >= 0:
//     r^2 > |P - c|^2.  Otherwise the sphere/segment test sub_0c74440 (inlined in
//     the image) on each edge with a negative edge function, in the order bc, ca,
//     ab, stopping at the first hit.
bool sub_0c74510(const Unk_Vec4 &s, const Unk_Vec4 &a, const Unk_Vec4 &b, const Unk_Vec4 &c)
{
    const __m128 S = s.m;
    const __m128 zero = _mm_setzero_ps();
    const __m128 v[3] = { a.m, b.m, c.m };
    float d2[3];
    for (int k = 0; k < 3; ++k) {
        const __m128 d = _mm_sub_ps(v[k], S);
        d2[k] = Lane0(UnkV_HSum3(_mm_mul_ps(d, d)));
    }
    int nearest = d2[0] > d2[1] ? 1 : 0;
    if (d2[nearest] > d2[2])
        nearest = 2;
    const float r = Lane0(UnkV_Splat3(S));
    const float r2 = r * r;
    if (r2 > d2[nearest])
        return true;

    const __m128 dir = _mm_sub_ps(v[nearest], S);
    const __m128 n = _mm_mul_ps(dir, UnkV_RsqrtNR(UnkV_Dot3(dir, dir)));
    const __m128 sep = _mm_blend_ps(n, _mm_sub_ps(zero, _mm_add_ps(UnkV_Splat3(S), UnkV_Dot3(S, n))), 8);
    int inFront = 0;
    for (int k = 0; k < 3; ++k)
        if (Lane0(UnkV_Dot4(sep, WithW1(v[k]))) > 0.0f)
            ++inFront;
    if (inFront == 3)
        return false;

    const __m128 cr = Cross3(_mm_sub_ps(b.m, a.m), _mm_sub_ps(c.m, a.m));
    const float len2 = Lane0(UnkV_HSum3(_mm_mul_ps(cr, cr)));
    if (!(len2 > 1.17549435e-38f))
        return sub_0c74440(s, a, b) || sub_0c74440(s, b, c) || sub_0c74440(s, c, a);

    const float len = Lane0(_mm_sqrt_ss(_mm_set_ss(len2)));
    const __m128 N = _mm_mul_ps(cr, UnkV_RecipNR(_mm_set1_ps(len)));
    const __m128 plane = _mm_blend_ps(N, _mm_sub_ps(zero, UnkV_Dot3(a.m, N)), 8);
    const __m128 P = _mm_sub_ps(S, _mm_mul_ps(N, UnkV_Dot4(WithW1(S), plane)));
    const __m128 pa = _mm_sub_ps(a.m, P), pb = _mm_sub_ps(b.m, P), pc = _mm_sub_ps(c.m, P);
    const float u = Lane0(UnkV_HSum3(_mm_mul_ps(N, Cross3(pb, pc))));
    const float w = Lane0(UnkV_HSum3(_mm_mul_ps(N, Cross3(pa, pb))));
    const float vv = Lane0(UnkV_HSum3(_mm_mul_ps(N, Cross3(pc, pa))));
    if (w >= 0.0f && u >= 0.0f && vv >= 0.0f) {
        const __m128 d = _mm_sub_ps(P, S);
        return r2 > Lane0(UnkV_HSum3(_mm_mul_ps(d, d)));
    }
    bool hit = false;
    if (u < 0.0f)
        hit = sub_0c74440(s, b, c);
    if (vv < 0.0f && !hit)
        hit = sub_0c74440(s, c, a);
    if (w < 0.0f && !hit)
        hit = sub_0c74440(s, a, b);
    return hit;
}

// @func 0x00c74d70
// Bounding sphere of n points (Ritter's two-pass method).  Pass 1 keeps, per axis,
// the point with the smallest and the largest coordinate (strict compares; initial
// extremes +/-FLT_MAX).  The axis whose extreme pair is farthest apart (ties keep
// the earlier axis; distances are rsqrt-refined) seeds the sphere: center = midpoint,
// radius = half the distance.  Pass 2 grows the sphere over all points
// (GrowToPoint, stored after every point that changes it).  No callers in the image.
Unk_Vec4 sub_0c74d70(int n, const Unk_Vec4 *pts)
{
    __m128 minPt[3], maxPt[3];
    for (int a = 0; a < 3; ++a) {
        minPt[a] = _mm_set1_ps(3.40282347e+38f);
        maxPt[a] = _mm_set1_ps(-3.40282347e+38f);
    }
    for (int i = 0; i < n; ++i) {
        const __m128 p = pts[i].m;
        for (int a = 0; a < 3; ++a) {
            float pc[4], mn[4], mx[4];
            _mm_storeu_ps(pc, p);
            _mm_storeu_ps(mn, minPt[a]);
            if (UnkV_AllTrue(_mm_cmplt_ps(_mm_set1_ps(pc[a]), _mm_set1_ps(mn[a]))))
                minPt[a] = p;
            _mm_storeu_ps(mx, maxPt[a]);
            if (UnkV_AllTrue(_mm_cmplt_ps(_mm_set1_ps(mx[a]), _mm_set1_ps(pc[a]))))
                maxPt[a] = p;
        }
    }

    int best = 0;
    __m128 d = _mm_sub_ps(maxPt[0], minPt[0]);
    __m128 bestLen = UnkV_SafeSqrt(UnkV_Dot3(d, d));
    if (!UnkV_AllTrue(_mm_cmplt_ps(_mm_setzero_ps(), bestLen)))
        bestLen = _mm_setzero_ps();
    for (int a = 1; a < 3; ++a) {
        d = _mm_sub_ps(maxPt[a], minPt[a]);
        const __m128 len = UnkV_SafeSqrt(UnkV_Dot3(d, d));
        if (UnkV_AllTrue(_mm_cmplt_ps(bestLen, len))) {
            bestLen = len;
            best = a;
        }
    }

    const __m128 half = _mm_set1_ps(0.5f);
    __m128 s = _mm_mul_ps(_mm_add_ps(minPt[best], maxPt[best]), half);
    s = _mm_blend_ps(s, _mm_mul_ps(bestLen, half), 8);
    for (int i = 0; i < n; ++i)
        GrowToPoint(&s, pts[i].m);
    return Unk_Vec4(s);
}

// @func 0x00c75160
// Clips segment *p0..*p1 to sphere s.  Works with the unit direction u of the
// segment and the unit direction to the center (both forced to 0 when the squared
// length is not above 1e-30).  Quadratic t^2 + b t + c = 0 with
// b = -2 * |c - p0| * (dirToCenter . u), c = |c - p0|^2 - r^2, disc = b^2 - 4c.
// Returns false when disc < 0, when both roots are behind p0 (t1 < 0) or when the
// near root lies beyond the segment (len < t0).  Otherwise moves p0 to p0 + u*t0 when
// t0 > 0 and p1 to p0 + u*t1 when t1 < len, and returns true.
bool sub_0c75160(const Unk_Vec4 &s, Unk_Vec4 *p0, Unk_Vec4 *p1)
{
    const __m128 zero = _mm_setzero_ps();
    const __m128 a = p0->m;
    const __m128 toC = _mm_sub_ps(s.m, a);
    const __m128 n2 = UnkV_Dot3(toC, toC);
    const __m128 rs = UnkV_RsqrtNR(n2);
    const __m128 dist = _mm_and_ps(_mm_mul_ps(n2, rs), _mm_cmple_ps(_mm_set1_ps(1.17549435e-38f), n2));
    const __m128 dirC = _mm_blendv_ps(zero, _mm_mul_ps(toC, rs), _mm_cmplt_ps(_mm_set1_ps(1e-30f), n2));

    const __m128 seg = _mm_sub_ps(p1->m, a);
    const __m128 l2 = UnkV_Dot3(seg, seg);
    const __m128 rl = UnkV_RsqrtNR(l2);
    const __m128 u = _mm_blendv_ps(zero, _mm_mul_ps(seg, rl), _mm_cmplt_ps(_mm_set1_ps(1e-30f), l2));
    const __m128 r2 = UnkV_Splat3(_mm_mul_ps(s.m, s.m));

    const __m128 b = _mm_mul_ps(UnkV_Dot3(dirC, u), _mm_mul_ps(dist, _mm_set1_ps(-2.0f)));
    const __m128 c4 = _mm_mul_ps(_mm_sub_ps(_mm_mul_ps(dist, dist), r2), _mm_set1_ps(4.0f));
    const __m128 disc = _mm_sub_ps(_mm_mul_ps(b, b), c4);
    if (!UnkV_AllTrue(_mm_cmple_ps(zero, disc)))
        return false;

    const __m128 sq = UnkV_SafeSqrt(disc);
    const __m128 nb = _mm_sub_ps(zero, b);
    const __m128 inv2 = UnkV_RecipNR(_mm_set1_ps(2.0f));
    const __m128 t1 = _mm_mul_ps(inv2, _mm_add_ps(nb, sq));
    if (UnkV_AllTrue(_mm_cmplt_ps(t1, zero)))
        return false;
    const __m128 t0 = _mm_mul_ps(inv2, _mm_sub_ps(nb, sq));
    const __m128 len = _mm_and_ps(_mm_cmple_ps(_mm_set1_ps(1.17549435e-38f), l2), _mm_mul_ps(l2, rl));
    if (UnkV_AllTrue(_mm_cmplt_ps(len, t0)))
        return false;
    if (UnkV_AllTrue(_mm_cmplt_ps(zero, t0)))
        p0->m = _mm_add_ps(a, _mm_mul_ps(u, t0));
    if (UnkV_AllTrue(_mm_cmplt_ps(t1, len)))
        p1->m = _mm_add_ps(a, _mm_mul_ps(u, t1));
    return true;
}

// @func 0x00c75380
// Line/sphere intersection for the line through p0 and p1 (center c, scalar
// radius r): solves a t^2 + b t + c' = 0 with a = |p1 - p0|^2, b = 2 (p0 - c).(p1 - p0),
// c' = |p0 - c|^2 - r^2.  Returns false when a < 1e-16 or the discriminant is
// negative; otherwise writes t0 = (-b - sqrt(disc)) / 2a and t1 = (-b + sqrt(disc)) / 2a
// (splatted 16-byte scalars) and returns true.
bool sub_0c75380(const Unk_Vec4 &c, const Unk_Vec4 &r, const Unk_Vec4 &p0, const Unk_Vec4 &p1,
                 Unk_Vec4 *t0, Unk_Vec4 *t1)
{
    const __m128 d = _mm_sub_ps(p1.m, p0.m);
    const float a = Lane0(UnkV_HSum3(_mm_mul_ps(d, d)));
    if (1.00000002e-16f > a)
        return false;
    const __m128 aa = _mm_set1_ps(a);
    const __m128 m = _mm_sub_ps(p0.m, c.m);
    const __m128 b = _mm_add_ps(UnkV_Dot3(m, d), UnkV_Dot3(m, d));
    const __m128 cc = _mm_sub_ps(UnkV_Dot3(m, m), _mm_mul_ps(r.m, r.m));
    const __m128 disc = _mm_sub_ps(_mm_mul_ps(b, b), _mm_mul_ps(cc, _mm_mul_ps(aa, _mm_set1_ps(4.0f))));
    if (0.0f > Lane0(disc))
        return false;
    const __m128 sq = UnkV_SafeSqrt(disc);
    const __m128 nb = _mm_sub_ps(_mm_setzero_ps(), b);
    const __m128 inv = UnkV_RecipNR(_mm_add_ps(aa, aa));
    t0->m = _mm_mul_ps(inv, _mm_sub_ps(nb, sq));
    t1->m = _mm_mul_ps(inv, _mm_add_ps(nb, sq));
    return true;
}
