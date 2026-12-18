// shared/src/ndlib/render/frustum-corners.cpp (TU 1273, 0xadd950..0xae03f5, 12 functions;
// all reconstructed here).  Reconstruction by o55-rnd-1; sub_0addd00, sub_0ade080, sub_0aded00
// and sub_0adef80 by render-30.  Path from the assert strings (unique-cpp-path-string).
//
// sub_0addb40 computes the 8 world-space corners of a camera frustum between two distances
// (clip-space corners (+-w, +-w, z(w), w) through the inverse of the camera matrix at +0xc0);
// sub_0ade240 intersects a line with a plane.
//
// sub_0aded00 (render-30) builds six planes around two corner sets (sub_0addd00 per face,
// about the mean of the 16 corners) and hands them to sub_0ade2c0; sub_0ade080 and
// sub_0adef80 are uncalled out-of-line helpers (2-D line intersection on the plane's two
// minor axes; farthest of four points along a direction).
//
// render-47: sub_0ade2c0 (corners from the six planes: four side edges from adjacent side planes
// through the inline sub_0ade080, cut with near and far through the inline sub_0ade240) and
// sub_0adf0b0 (slides corners along the frustum edges onto planes through the farthest near /
// far corner, inline sub_0adef80 / sub_0ade240; no callers).
//
// CreateOutlinePolygon (render-47): the frustum's 2-D shadow outline, from three corner tables,
// as triangles against its bounding rectangle (caller RenderSunlightShadow).  The file is complete.
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/simd-vec.h"
#include "unk/render.h"
#include "unk/assert.h"

// @func 0x00add950 sym=_ZL11sub_0add950PcmPKcz
// @func 0x00adda10 sym=_ZL11sub_0adda10PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0add950, sub_0adda10)

// @func 0x00addb30
// Empty in the image (a single ret); no callers.
void sub_0addb30()
{
}

// @func 0x00addb40
// Negative distances select the camera's own near (+0x248) / far (+0x24c).
void sub_0addb40(Unk_Vec4f* pCorners, const Unk_RenderCamera* pCam, float nearDist, float farDist)
{
    if (farDist < 0.0f)
        farDist = pCam->m_24c;
    if (nearDist < 0.0f)
        nearDist = pCam->m_248;

    const float zNear = nearDist * pCam->m_080.row[2].m[2] + pCam->m_080.row[3].m[2];
    const float zFar  = farDist * pCam->m_080.row[2].m[2] + pCam->m_080.row[3].m[2];

    Unk_Vec4 corners[8];
    corners[0] = _mm_setr_ps( nearDist,  nearDist, zNear, nearDist);
    corners[1] = _mm_setr_ps(-nearDist,  nearDist, zNear, nearDist);
    corners[2] = _mm_setr_ps( nearDist, -nearDist, zNear, nearDist);
    corners[3] = _mm_setr_ps(-nearDist, -nearDist, zNear, nearDist);
    corners[4] = _mm_setr_ps( farDist,   farDist,  zFar,  farDist);
    corners[5] = _mm_setr_ps(-farDist,   farDist,  zFar,  farDist);
    corners[6] = _mm_setr_ps( farDist,  -farDist,  zFar,  farDist);
    corners[7] = _mm_setr_ps(-farDist,  -farDist,  zFar,  farDist);

    Unk_Mat44 inv = sub_0cd0c90(pCam->m_0c0);
    for (uint32_t i = 0; i < 8; ++i) {
        __m128 c = corners[i].m;
        __m128 p = _mm_add_ps(_mm_mul_ps(inv.row[0].m, UnkV_Splat0(c)), _mm_mul_ps(UnkV_Splat1(c), inv.row[1].m));
        p = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(c), inv.row[2].m), p);
        p = _mm_add_ps(_mm_mul_ps(UnkV_Splat3(c), inv.row[3].m), p);
        UnkR_Store(pCorners[i], _mm_mul_ps(p, UnkV_RecipNR(UnkV_Splat3(p))));
    }
}

// @func 0x00ade240
// Point where the line through `point` along `dir` meets `plane`:
// point - dir * (dot4(plane, point) / dot3(plane, dir)).  No callers (inlined elsewhere).
Unk_Vec4 sub_0ade240(Unk_Vec4 plane, Unk_Vec4 point, Unk_Vec4 dir)
{
    __m128 num = UnkV_Dot4(plane.m, point.m);
    // Q14: swapped-pair sum order [V 0xade275]
    __m128 den = UnkV_Dot3P(plane.m, dir.m);
    return _mm_sub_ps(point.m, _mm_mul_ps(dir.m, _mm_mul_ps(num, UnkV_RecipNR(den))));
}

// (p.xyz, 1) [V 0x116f550 blend].
static inline __m128 Fc_Point(const Unk_Vec4f& p)
{
    return _mm_blend_ps(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), UnkR_Load(p), 7);
}

// @func 0x00addd00
// Plane for face (i0, i1, i2, i3) of two corner sets: the normal is the normalised sum of the
// two faces' normals ((p1 - p0) x (p2 - p0)); the eight face points are measured from `centre`
// and the extreme distance with the larger magnitude (the minimum when |max| < |min|) is
// moved into the plane's w.  No other callers than sub_0aded00.
Unk_Vec4 sub_0addd00(const Unk_Vec4f* pA, const Unk_Vec4f* pB, uint32_t i0, uint32_t i1, uint32_t i2,
                     uint32_t i3, const Unk_Vec4* pCentre)
{
    const __m128 zero = _mm_setzero_ps();
    const __m128 a0 = UnkR_Load(pA[i0]), a1 = UnkR_Load(pA[i1]), a2 = UnkR_Load(pA[i2]);
    const __m128 b0 = UnkR_Load(pB[i0]), b1 = UnkR_Load(pB[i1]), b2 = UnkR_Load(pB[i2]);
    const __m128 nA = UnkR_Normalize(UnkR_Cross(_mm_sub_ps(a1, a0), _mm_sub_ps(a2, a0)));
    const __m128 nB = UnkR_Normalize(UnkR_Cross(_mm_sub_ps(b1, b0), _mm_sub_ps(b2, b0)));
    const __m128 n = _mm_blend_ps(
        UnkR_Normalize(_mm_add_ps(_mm_blend_ps(nA, zero, 8), _mm_blend_ps(nB, zero, 8))), zero, 8);
    const __m128 c = pCentre->m;
#define FC_DIST(p) UnkV_Dot3(_mm_blend_ps(_mm_sub_ps((p), c), zero, 8), n)
    const __m128 dA0 = FC_DIST(a0), dA1 = FC_DIST(a1), dA2 = FC_DIST(a2), dA3 = FC_DIST(UnkR_Load(pA[i3]));
    const __m128 dB0 = FC_DIST(b0), dB1 = FC_DIST(b1), dB2 = FC_DIST(b2), dB3 = FC_DIST(UnkR_Load(pB[i3]));
#undef FC_DIST
    const __m128 lo = _mm_min_ps(_mm_min_ps(_mm_min_ps(dA0, dA1), _mm_min_ps(dA2, dA3)),
                                 _mm_min_ps(_mm_min_ps(dB0, dB1), _mm_min_ps(dB2, dB3)));
    const __m128 hi = _mm_max_ps(_mm_max_ps(_mm_max_ps(dA0, dA1), _mm_max_ps(dA2, dA3)),
                                 _mm_max_ps(_mm_max_ps(dB0, dB1), _mm_max_ps(dB2, dB3)));
    const __m128 ext = UnkV_AllTrue(_mm_cmplt_ps(UnkV_Abs(hi), UnkV_Abs(lo))) ? lo : hi;
    const __m128 cn = UnkV_Dot3(_mm_blend_ps(c, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8), n);
    return _mm_blend_ps(n, _mm_sub_ps(zero, _mm_add_ps(ext, cn)), 8);
}

// @func 0x00ade080
// Normal of the plane through the origin spanned by *pA and *pB (normalised cross product,
// w = 0) into *pNormal; then, dropping the normal's dominant axis k, the 2-D homogeneous
// lines (a.u, a.v, a.w) x (b.u, b.v, b.w) give the point (x / z, y / z) written to the two
// remaining components of *pOut (k = 0, w = 1).  No callers (inlined elsewhere).
void sub_0ade080(Unk_Vec4f* pOut, Unk_Vec4f* pNormal, const Unk_Vec4f* pA, const Unk_Vec4f* pB)
{
    const __m128 zero = _mm_setzero_ps();
    const __m128 n = UnkR_Normalize(UnkR_Cross(UnkR_Load(*pA), UnkR_Load(*pB)));
    UnkR_Store(*pNormal, _mm_blend_ps(n, zero, 8));
    const __m128 an = UnkV_Abs(_mm_blend_ps(n, zero, 8));
    const float ax = _mm_cvtss_f32(an);
    const float ay = _mm_cvtss_f32(_mm_permute_ps(an, 0x55));
    const float az = _mm_cvtss_f32(_mm_permute_ps(an, 0xaa));
    const bool yOverX = ax < ay;
    const bool zDominant = (yOverX ? ay : ax) < az;
    const uint32_t k = zDominant ? 2 : (uint32_t)yOverX;
    const uint32_t iu = zDominant ? 0 : (uint32_t)!yOverX;
    const uint32_t iv = zDominant ? 1 : 2;
    const Unk_Vec4f& a = *pA;
    const Unk_Vec4f& b = *pB;
    const __m128 l = UnkR_Cross(_mm_setr_ps(a.m[iu], a.m[iv], a.m[3], 0.0f),
                                _mm_setr_ps(b.m[iu], b.m[iv], b.m[3], 0.0f));
    const __m128 inv = UnkV_RecipNR(_mm_permute_ps(l, 0xaa));
    pOut->m[iu] = _mm_cvtss_f32(_mm_mul_ps(_mm_permute_ps(l, 0x00), inv));
    pOut->m[iv] = _mm_cvtss_f32(_mm_mul_ps(_mm_permute_ps(l, 0x55), inv));
    pOut->m[k] = 0.0f;
    pOut->m[3] = 1.0f;
}

// @func 0x00ade2c0
// (render-47) Corners from six planes (near, far, then the four sides 0145, 1357, 3276, 2064
// as built by sub_0aded00): the four side edges are the lines where adjacent side planes meet
// (planes 5/2, 2/3, 3/4, 4/5; direction and a point through the inline sub_0ade080), and each
// edge is cut with the near plane (corners 0, 1, 3, 2) and the far plane (4, 5, 7, 6) through
// the inline sub_0ade240.  Only caller sub_0aded00.
void sub_0ade2c0(Unk_Vec4f* pCorners, const Unk_Vec4* pPlanes)
{
    Unk_Vec4f dirs[4];
    Unk_Vec4f points[4];
    sub_0ade080(&points[0], &dirs[0], (const Unk_Vec4f*)&pPlanes[5], (const Unk_Vec4f*)&pPlanes[2]);
    sub_0ade080(&points[1], &dirs[1], (const Unk_Vec4f*)&pPlanes[2], (const Unk_Vec4f*)&pPlanes[3]);
    sub_0ade080(&points[2], &dirs[2], (const Unk_Vec4f*)&pPlanes[3], (const Unk_Vec4f*)&pPlanes[4]);
    sub_0ade080(&points[3], &dirs[3], (const Unk_Vec4f*)&pPlanes[4], (const Unk_Vec4f*)&pPlanes[5]);
    // Edge e -> corner: 0 -> 0, 1 -> 1, 2 -> 3, 3 -> 2 (plus 4 on the far plane), in this order.
#define FC_CUT(corner, plane, e) \
    UnkR_Store(pCorners[corner], sub_0ade240(pPlanes[plane], UnkR_Load(points[e]), UnkR_Load(dirs[e])).m)
    FC_CUT(0, 0, 0);
    FC_CUT(1, 0, 1);
    FC_CUT(3, 0, 2);
    FC_CUT(2, 0, 3);
    FC_CUT(4, 1, 0);
    FC_CUT(5, 1, 1);
    FC_CUT(7, 1, 2);
    FC_CUT(6, 1, 3);
#undef FC_CUT
}

// @func 0x00aded00
// Six planes around two corner sets (faces near 0-3, far 4-7, 0145, 1357, 3276, 2064, each
// through sub_0addd00 about the mean of the 16 corners), then sub_0ade2c0(pA, planes).
void sub_0aded00(Unk_Vec4f* pA, const Unk_Vec4f* pB)
{
    __m128 sumA = _mm_setzero_ps();
    __m128 sumB = _mm_setzero_ps();
    for (int i = 0; i < 8; ++i) {
        sumA = _mm_add_ps(sumA, Fc_Point(pA[i]));
        sumB = _mm_add_ps(sumB, Fc_Point(pB[i]));
    }
    const Unk_Vec4 centre = _mm_mul_ps(_mm_add_ps(sumB, sumA), UnkV_RecipNR(_mm_set1_ps(16.0f)));
    Unk_Vec4 planes[6];
    planes[0] = sub_0addd00(pA, pB, 0, 1, 2, 3, &centre);
    planes[1] = sub_0addd00(pA, pB, 4, 5, 6, 7, &centre);
    planes[2] = sub_0addd00(pA, pB, 0, 1, 4, 5, &centre);
    planes[3] = sub_0addd00(pA, pB, 1, 3, 5, 7, &centre);
    planes[4] = sub_0addd00(pA, pB, 3, 2, 7, 6, &centre);
    planes[5] = sub_0addd00(pA, pB, 2, 0, 6, 4, &centre);
    sub_0ade2c0(pA, planes);
}

// @func 0x00adef80
// The point among pPoints[first .. first + 3] (as (xyz, 1)) farthest along *pDir from
// *pOrigin (dot3 of the difference); ties keep the earlier point.  No callers.
Unk_Vec4 sub_0adef80(const Unk_Vec4f* pPoints, uint32_t first, const Unk_Vec4* pOrigin, const Unk_Vec4* pDir)
{
    uint32_t best = first;
    __m128 bestDist = UnkV_Dot3(pDir->m, _mm_sub_ps(Fc_Point(pPoints[first]), pOrigin->m));
    for (uint32_t i = first + 1; i <= first + 3; ++i) {
        const __m128 d = UnkV_Dot3(pDir->m, _mm_sub_ps(Fc_Point(pPoints[i]), pOrigin->m));
        if (UnkV_AllTrue(_mm_cmplt_ps(bestDist, d))) {
            bestDist = d;
            best = i;
        }
    }
    return Fc_Point(pPoints[best]);
}

// @func 0x00adf0b0
// (render-47) Slides the eight corners along the four frustum edges (corner i to i + 4,
// normalised, w cleared) onto planes of normal *pNormal.  With clipNear, the near corners 0..3
// move onto the plane through the near corner farthest along the normal from *pPoint (the
// inline sub_0adef80 / sub_0ade240); with clipFar, corners 4..7 are set to the (possibly just
// moved) near corners 0..3 slid onto the plane through the farthest far corner.  No callers.
void sub_0adf0b0(Unk_Vec4f* pCorners, const Unk_Vec4* pPoint, const Unk_Vec4* pNormal, bool clipNear, bool clipFar)
{
    const __m128 zero = _mm_setzero_ps();
    Unk_Vec4 dirs[4];
    for (int i = 0; i < 4; ++i)
        dirs[i] = _mm_blend_ps(UnkR_Normalize(_mm_sub_ps(Fc_Point(pCorners[i + 4]), Fc_Point(pCorners[i]))), zero, 8);

    if (clipNear) {
        const __m128 n = pNormal->m;
        const Unk_Vec4 pt = sub_0adef80(pCorners, 0, pPoint, pNormal);
        const Unk_Vec4 plane = _mm_blend_ps(n, _mm_sub_ps(zero, UnkV_Dot3(n, pt.m)), 8);
        for (int i = 0; i < 4; ++i)
            UnkR_Store(pCorners[i], sub_0ade240(plane, Fc_Point(pCorners[i]), dirs[i]).m);
    }
    if (clipFar) {
        const __m128 n = pNormal->m;
        const Unk_Vec4 pt = sub_0adef80(pCorners, 4, pPoint, pNormal);
        const Unk_Vec4 plane = _mm_blend_ps(n, _mm_sub_ps(zero, UnkV_Dot3(n, pt.m)), 8);
        for (int i = 0; i < 4; ++i)
            UnkR_Store(pCorners[i + 4], sub_0ade240(plane, Fc_Point(pCorners[i]), dirs[i]).m);
    }
}

// =============================================================================================
// CreateOutlinePolygon (render-47).
// =============================================================================================

static const char s_fcFile[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/frustum-corners.cpp";

// Corner indices of the six faces (near, far, 0451, 2640, 3762, 1573) [V rodata 0x116f5e0].
static const uint8_t s_fcFaces[6][4] = {
    {0, 1, 3, 2}, {4, 6, 7, 5}, {0, 4, 5, 1}, {2, 6, 4, 0}, {3, 7, 6, 2}, {1, 5, 7, 3},
};
// Six-corner outlines when two faces face the same way [V rodata 0x116f6a0], indexed by
// (f0 << 2) | (f1 - 2) for f0 < 2, 8 + (f1 == 5) for f0 == 2, f0 + 7 otherwise.
static const uint8_t s_fcTwoFaceOutline[12][6] = {
    {3, 2, 0, 4, 5, 1}, {1, 3, 2, 6, 4, 0}, {0, 1, 3, 7, 6, 2}, {2, 0, 1, 5, 7, 3},
    {6, 7, 5, 1, 0, 4}, {7, 5, 4, 0, 2, 6}, {5, 4, 6, 2, 3, 7}, {4, 6, 7, 3, 1, 5},
    {5, 1, 0, 2, 6, 4}, {0, 4, 5, 7, 3, 1}, {4, 0, 2, 3, 7, 6}, {6, 2, 3, 1, 5, 7},
};
// Six-corner outlines when three faces do [V rodata 0x116f6f0].
static const uint8_t s_fcThreeFaceOutline[4][6] = {
    {4, 5, 1, 3, 2, 6}, {5, 7, 3, 2, 0, 4}, {0, 1, 3, 7, 6, 4}, {2, 0, 1, 5, 7, 6},
};
// Bounding-rectangle corner for an outline-vertex code (bit 0 min x, 1 max x, 2 min y,
// 3 max y) [V rodata 0x116f710].  INFERRED size: codes reach 10; entry 11 may be padding.
static const uint32_t s_fcCodeCorner[12] = {0, 1, 2, 0, 3, 3, 2, 0, 4, 1, 4, 0};

// (p.x, p.y, 0, p.w) [V blend 0xb, 0xadf9e8].
static inline __m128 Fc_Point2(const Unk_Vec4f& p)
{
    return _mm_blend_ps(_mm_setzero_ps(), UnkR_Load(p), 0xb);
}

// @func 0x00adf840
// (render-47) Shadow outline of eight frustum corners in the xy plane, as triangles between
// the outline and its bounding rectangle.  The corners are scaled by `scale` about the centre
// of their bounds; faces whose 2-D winding (z of the cross product of two normalised edges) is
// clearly positive or negative (|z| > 1e-4) are counted per sign, and the smaller set (1..3
// faces, assert 'numFaces <= 3') selects the outline from the tables above.  Consecutive
// outline corners closer than 1e-20 are merged, the outline is reversed when the 2-D winding
// of its first non-degenerate corner triple is negative, every corner gets a
// code for the bounding-box sides it lies on, and for each outline edge (a, b) the triangle
// a, rectangle corner (from the last non-zero code), b is written to pOut as 2-D floats from
// float index *pCount.  On return *pCount = (*pCount + 6 * n) >> 1, which is the vertex count
// when the caller starts it at 0 (RenderSunlightShadow does).
void CreateOutlinePolygon(const Unk_Vec4f* pPoints, int32_t* pCount, void* pOut, float scale)
{
    float* pFloats = (float*)pOut;
    const __m128 zero = _mm_setzero_ps();
    const __m128 s = _mm_set1_ps(scale);

    __m128 lo = UnkR_Load(pPoints[0]);
    __m128 hi = lo;
    for (int i = 1; i < 8; ++i) {
        lo = _mm_min_ps(lo, UnkR_Load(pPoints[i]));
        hi = _mm_max_ps(hi, UnkR_Load(pPoints[i]));
    }
    const __m128 centre = _mm_mul_ps(_mm_add_ps(_mm_blend_ps(lo, zero, 8), _mm_blend_ps(hi, zero, 8)),
                                     _mm_set1_ps(0.5f));
    Unk_Vec4f pts[8];
    for (int i = 0; i < 8; ++i)
        UnkR_Store(pts[i], _mm_add_ps(centre, _mm_mul_ps(s, _mm_sub_ps(Fc_Point(pPoints[i]), centre))));

    // Faces by the sign of their 2-D winding.
    uint32_t negFaces[6];   // [rbp-0x60]
    uint32_t posFaces[6];   // [rbp-0x40]
    uint32_t numNeg = 0;
    uint32_t numPos = 0;
    for (uint32_t f = 0; f < 6; ++f) {
        const __m128 a = Fc_Point2(pts[s_fcFaces[f][0]]);
        const __m128 e1 = UnkR_Normalize(_mm_sub_ps(Fc_Point2(pts[s_fcFaces[f][1]]), a));
        const __m128 e2 = UnkR_Normalize(_mm_sub_ps(Fc_Point2(pts[s_fcFaces[f][2]]), a));
        const __m128 z = UnkV_Splat0(
            _mm_sub_ps(_mm_mul_ps(e1, _mm_permute_ps(e2, 9)), _mm_mul_ps(_mm_permute_ps(e1, 9), e2)));
        if (_mm_cvtss_f32(UnkV_Abs(z)) > 1e-4f) {
            if (_mm_movemask_ps(z) != 0)
                negFaces[numNeg++] = f;
            else
                posFaces[numPos++] = f;
        }
    }
    uint32_t numFaces = numPos < numNeg ? numPos : numNeg;
    const uint32_t* pFaces = numPos > numNeg ? negFaces : posFaces;
    RECON_ASSERT(numFaces <= 3, "numFaces <= 3", s_fcFile, "CreateOutlinePolygon", 0x13d);

    // The outline (corner indices).  With no face selected the three-face branch reads the
    // uninitialised face list, as the original does.
    const uint8_t* pSrc;
    uint32_t n;
    if (numFaces == 1) {
        pSrc = s_fcFaces[pFaces[0]];
        n = 4;
    } else if (numFaces == 2) {
        const uint32_t f0 = pFaces[0];
        const uint32_t f1 = pFaces[1];
        uint32_t idx;
        if (f0 <= 1)
            idx = (f1 - 2) | (f0 << 2);
        else if (f0 == 2)
            idx = (f1 == 5) | 8;
        else
            idx = f0 + 7;
        pSrc = s_fcTwoFaceOutline[idx];
        n = 6;
    } else {
        uint32_t idx;
        if (pFaces[1] == 3)
            idx = 2;
        else if (pFaces[1] == 2)
            idx = pFaces[2] == 5;
        else
            idx = 3;
        if (pFaces[0] == 1)
            idx ^= 3;
        pSrc = s_fcThreeFaceOutline[idx];
        n = 6;
    }
    uint8_t poly[6];   // [rbp-0xe6]
    memcpy(poly, pSrc, n);

    // Merge corners that coincide with the next one (3-D distance, w = 1).
    for (uint32_t i = 0; i < n;) {
        const __m128 d = _mm_sub_ps(Fc_Point(pts[poly[i]]), Fc_Point(pts[poly[(i + 1) % n]]));
        const float len = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)));
        if (len <= 1e-20) {
            --n;
            for (uint32_t j = i; j < n; ++j)
                poly[j] = poly[j + 1];
        } else {
            ++i;
        }
    }

    // Winding of the first corner triple (or of corners 1..3 when it is degenerate; poly[3] is
    // read even when fewer corners are left).
    __m128 normal;
    {
        const __m128 a = Fc_Point2(pts[poly[0]]);
        const __m128 b = Fc_Point2(pts[poly[1]]);
        const __m128 c = Fc_Point2(pts[poly[2]]);
        const __m128 cr = UnkR_Cross(UnkR_Normalize(_mm_sub_ps(b, a)), UnkR_Normalize(_mm_sub_ps(c, a)));
        const __m128 crw = _mm_blend_ps(cr, zero, 8);
        if (_mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(crw, crw))) <= 1e-20) {
            const __m128 d = Fc_Point2(pts[poly[3]]);
            normal = _mm_blend_ps(
                UnkR_Cross(UnkR_Normalize(_mm_sub_ps(c, b)), UnkR_Normalize(_mm_sub_ps(d, b))), zero, 8);
        } else {
            normal = crw;
        }
    }
    uint8_t ordered[7];   // [rbp-0xed]
    if (_mm_movemask_ps(_mm_permute_ps(normal, 0xaa)) != 0) {
        for (uint32_t k = 0; k < n; ++k)
            ordered[k] = poly[n - 1 - k];
    } else if (n != 0) {
        memcpy(ordered, poly, n);
    }
    ordered[n] = ordered[0];

    // Bounds of the outline and the side codes of its corners.
    const __m128 first = UnkR_Load(pts[ordered[0]]);
    __m128 bmin = first;
    __m128 bmax = first;
    for (uint32_t k = 1; k < n; ++k) {
        bmin = _mm_min_ps(bmin, UnkR_Load(pts[ordered[k]]));
        bmax = _mm_max_ps(bmax, UnkR_Load(pts[ordered[k]]));
    }
    const float minX = _mm_cvtss_f32(bmin), minY = _mm_cvtss_f32(_mm_movehdup_ps(bmin));
    const float maxX = _mm_cvtss_f32(bmax), maxY = _mm_cvtss_f32(_mm_movehdup_ps(bmax));
    uint32_t codes[7];   // [rbp-0x110]
    for (uint32_t k = 0; k < n; ++k) {
        const Unk_Vec4f& v = pts[ordered[k]];
        uint32_t code = 0;
        if (v.m[0] == minX)
            code = 1;
        else if (v.m[0] == maxX)
            code = 2;
        if (v.m[1] == minY)
            code |= 4;
        else if (v.m[1] == maxY)
            code |= 8;
        codes[k] = code;
    }
    codes[n] = codes[0];   // codes[0] is unset when n == 0 (original)
    const float rect[5][2] = {{0.0f, 0.0f}, {minX, minY}, {maxX, maxY}, {maxX, minY}, {minX, maxY}};

    // The last corner with a code (index -1 when there is none: codes[-1] is then read, an
    // out-of-bounds stack read in the original).
    int32_t last = (int32_t)n;
    if ((int32_t)n >= 0) {
        for (int64_t k = (int32_t)n;; --k) {
            if (codes[k] != 0) {
                last = (int32_t)k;
                break;
            }
            if (k <= 0) {
                last = (int32_t)k - 1;
                break;
            }
        }
    }
    uint32_t count = (uint32_t)*pCount;
    if (n != 0) {
        uint32_t code = codes[last];
        uint32_t o = count;
        __m128 v = first;
        for (uint32_t k = 0; k < n; ++k, o += 6) {
            pFloats[o + 0] = _mm_cvtss_f32(v);
            pFloats[o + 1] = _mm_cvtss_f32(_mm_movehdup_ps(v));
            const uint32_t corner = s_fcCodeCorner[code];
            pFloats[o + 2] = rect[corner][0];
            pFloats[o + 3] = rect[corner][1];
            v = UnkR_Load(pts[ordered[k + 1]]);
            pFloats[o + 4] = _mm_cvtss_f32(v);
            pFloats[o + 5] = _mm_cvtss_f32(_mm_movehdup_ps(v));
            if (codes[k + 1] != 0)
                code = codes[k + 1];
        }
        count += n * 6;
        *pCount = (int32_t)count;
    }
    *pCount = (int32_t)(count >> 1);
}
