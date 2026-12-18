// shared/src/gamelib/gameplay/ai/point-curve.cpp (TU 872, 0x866010..0x866e71, 8 functions).
// Reconstruction by o55-gai-1.  Path from the assert strings.
//
// A point curve is a count followed by up to sc_maxNumElems (x, y) points sorted by x; it is
// evaluated piecewise-linearly (sub_0866810, 42 callers in the game AI) or as a Bezier curve
// (EvaluateBezierCurve).  The file also holds 2D (xz) segment helpers on a 3-float vector.
//
// Names with image evidence: EvaluateBezierCurve (assert function name), sc_maxNumElems and
// m_count (assert text).
#include <math.h>
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"

#define POINT_CURVE_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/ai/point-curve.cpp"

static const int32_t sc_maxNumElems = 16;   // [N] assert text; value from 'cmp 0x11; jl' [V]

// Point curve.  [V layout: count at +0, points at +4, 8 bytes each]  The type name is unknown.
struct Unk_PointCurve
{
    struct Point { float x; float y; };
    int32_t m_count;                    // +0x00 [N 'pCurve->m_count']
    Point   m_points[sc_maxNumElems];   // +0x04
};

// Three floats, returned in xmm0 (x, y) and xmm1 (z).  [V]  The type name is unknown.
struct Unk_Vec3
{
    float x, y, z;
};

// Segment: two points (0x18 bytes). [V]
struct Unk_Segment3
{
    Unk_Vec3 m_p0;   // +0x00
    Unk_Vec3 m_p1;   // +0x0c
};

Unk_Vec3 sub_0866d60(const Unk_Vec3& a, const Unk_Vec3& b);
float    sub_0866d80(const Unk_Segment3& seg, float* pT, Unk_Vec3 p);

// @func 0x008666a0
// Intersection of two segments in the xz plane.  Parallel segments intersect when an end of
// one lies on the other (distance below FLT_EPSILON).  Otherwise *pTA / *pTB receive the
// intersection parameters and the segments intersect when both are in [0, 1].
// Kept as compiled: the parameter written to *pTA is the one computed from segment a's own
// direction (and *pTB from b's).
bool sub_08666a0(const Unk_Segment3& a, const Unk_Segment3& b, float* pTA, float* pTB)
{
    float dax = a.m_p1.x - a.m_p0.x;
    float daz = a.m_p1.z - a.m_p0.z;
    Unk_Vec3 db = sub_0866d60(b.m_p1, b.m_p0);
    Unk_Vec3 ab = sub_0866d60(a.m_p0, b.m_p0);
    float cross = dax * db.z - daz * db.x;
    if (fabsf(cross) < 1.1920929e-07f) {
        if (sub_0866d80(a, pTA, b.m_p0) < 1.1920929e-07f) {
            *pTB = 0.0f;
            return true;
        }
        if (sub_0866d80(b, pTB, a.m_p0) < 1.1920929e-07f) {
            *pTA = 0.0f;
            return true;
        }
        return false;
    }
    float invCross = 1.0f / cross;
    *pTA = (dax * ab.z - daz * ab.x) * invCross;
    *pTB = (db.x * ab.z - db.z * ab.x) * invCross;
    if (*pTA < 0.0f || *pTA > 1.0f)
        return false;
    return !(*pTB < 0.0f) & !(*pTB > 1.0f);
}

// @func 0x00866810
// Piecewise-linear value of the curve at x (clamped to the end points); 0 for a NULL or
// empty curve.
float sub_0866810(const Unk_PointCurve* pCurve, float x)
{
    if (!pCurve || pCurve->m_count == 0)
        return 0.0f;
    int32_t count = pCurve->m_count;
    if (pCurve->m_points[0].x > x)
        return pCurve->m_points[0].y;
    float result = 0.0f;
    int32_t i;
    for (i = 1; i < count; i++) {
        if (pCurve->m_points[i].x > x) {
            const Unk_PointCurve::Point& p0 = pCurve->m_points[i - 1];
            float t = (x - p0.x) / (pCurve->m_points[i].x - p0.x);
            t = t > 0.0f ? t : 0.0f;
            t = t < 1.0f ? t : 1.0f;
            result = (1.0f - t) * p0.y + t * pCurve->m_points[i].y;
            break;
        }
    }
    if (i == count)
        result = pCurve->m_points[count - 1].y;
    return result;
}

// @func 0x008668e0
// Name: DB 'EvaluateBezierCurve' [string-evidence].  Bezier value of the curve's y values at
// the parameter (x - x0) / (xn - x0), clamped to the end points outside [x0, xn].
float EvaluateBezierCurve(const Unk_PointCurve* pCurve, float x)
{
    if (!pCurve || pCurve->m_count == 0)
        return 0.0f;
    int32_t count = pCurve->m_count;
    if (pCurve->m_points[0].x > x)
        return pCurve->m_points[0].y;
    if (x > pCurve->m_points[count - 1].x)
        return pCurve->m_points[count - 1].y;
    float t = (x - pCurve->m_points[0].x) / (pCurve->m_points[count - 1].x - pCurve->m_points[0].x);
    float u = 1.0f - t;
    RECON_ASSERT(pCurve->m_count <= sc_maxNumElems, "pCurve->m_count <= sc_maxNumElems",
                 POINT_CURVE_FILE, "EvaluateBezierCurve", 0xeb);

    float tPow[sc_maxNumElems];
    float uPow[sc_maxNumElems];
    float factorial[sc_maxNumElems];
    tPow[0] = 1.0f;
    uPow[0] = 1.0f;
    factorial[0] = 1.0f;
    for (int32_t i = 1; i < sc_maxNumElems; i++) {
        tPow[i] = t * tPow[i - 1];
        uPow[i] = u * uPow[i - 1];
        factorial[i] = (float)i * factorial[i - 1];   // folded to constant stores (1, 1, 2, 6, ... 15!)
    }

    float sum = 0.0f;
    uint32_t n = count - 1;
    for (uint32_t i = 0; i < (uint32_t)pCurve->m_count; i++) {
        float binomial = factorial[count - 1] / (factorial[i] * factorial[n - i]);
        sum += tPow[i] * uPow[n - i] * binomial * pCurve->m_points[i].y;
    }
    return sum;
}

// @func 0x00866be0
// Weight of a point against a cone-like volume around a ray: d = p - origin, the curve gives
// the allowed radius at the distance along dir; returns min(1, perpendicular distance /
// radius).  INFERRED: dir is unit length.
float sub_0866be0(const Unk_Vec4& p, const Unk_Vec4& origin, const Unk_Vec4& dir,
                  const Unk_PointCurve* pCurve)
{
    __m128 d = _mm_sub_ps(p.m, origin.m);
    // Q14: swapped-pair add order in both sums.
    __m128 along = UnkV_HSum3P(_mm_mul_ps(dir.m, d));
    float radius = sub_0866810(pCurve, _mm_cvtss_f32(along));
    __m128 perp = _mm_sub_ps(d, _mm_mul_ps(UnkV_Splat0(along), dir.m));
    float dist = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3P(perp, perp)));
    if (dist > radius)
        return 1.0f;
    return dist / radius;
}

// @func 0x00866d50
// x of the curve's last point.
float sub_0866d50(const Unk_PointCurve* pCurve)
{
    return pCurve->m_points[pCurve->m_count - 1].x;
}

// @func 0x00866d60
// a - b.
Unk_Vec3 sub_0866d60(const Unk_Vec3& a, const Unk_Vec3& b)
{
    Unk_Vec3 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    return r;
}

// @func 0x00866d80
// Distance from p to the segment; *pT receives the parameter of the closest point (0 for a
// degenerate segment).  Kept as compiled: the parameter's projection ignores y although the
// squared length it is divided by includes it.
float sub_0866d80(const Unk_Segment3& seg, float* pT, Unk_Vec3 p)
{
    float dx = seg.m_p1.x - seg.m_p0.x;
    float dy = seg.m_p1.y - seg.m_p0.y;
    float dz = seg.m_p1.z - seg.m_p0.z;
    float lenSqr = dx * dx + dy * dy + dz * dz;
    float ex, ey, ez;
    if (lenSqr < 1.1920929e-07f) {
        *pT = 0.0f;
        ex = seg.m_p0.x - p.x;
        ey = seg.m_p0.y - p.y;
        ez = seg.m_p0.z - p.z;
    } else {
        float t = ((p.x - seg.m_p0.x) * dx + (p.z - seg.m_p0.z) * dz) * (1.0f / lenSqr);
        t = 0.0f > t ? 0.0f : t;
        t = 1.0f < t ? 1.0f : t;
        *pT = t;
        ex = (dx * t + seg.m_p0.x) - p.x;
        ey = (dy * t + seg.m_p0.y) - p.y;
        ez = (dz * t + seg.m_p0.z) - p.z;
    }
    // sqrtf, compiled to vsqrtss; written with the intrinsic because the freestanding build
    // turns sqrtf into a libc call.
    return _mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(ex * ex + ey * ey + ez * ez)));
}

// Reconstruction by player8.
#include "unk/player-tu0872-extra.h"

// @func 0x000866010
float sub_0866010(const Unk_PointCurve* curve, const Locator& frame, const Unk_Vec4& a, const Unk_Vec4& b)
{
    auto start = UnkQ_InvRotate(frame.m_rot.m,_mm_sub_ps(a.m,frame.m_pos.m));
    auto end = UnkQ_InvRotate(frame.m_rot.m,_mm_sub_ps(b.m,frame.m_pos.m));
    if (end[2]<start[2]) {
        auto tmp = end;
        end = start;
        start = tmp;
    }
    auto delta = _mm_sub_ps(end,start);
    auto positive = [](float x) { return x>0 ? x:0.f; };
    float result = 0;
    for (int i=1; i<curve->m_count; ++i) {
        auto left = curve->m_points[i-1];
        auto right = curve->m_points[i];
        if (start[2]>right.x || left.x>end[2]) continue;
        // Clip the line to this section of the curve's local z interval.
        float s = positive(left.x-start[2])/delta[2];
        float t = positive(end[2]-right.x)/delta[2];
        auto p = _mm_add_ps(start,_mm_mul_ps(delta,_mm_set1_ps(s)));
        auto q = _mm_sub_ps(end,_mm_mul_ps(delta,_mm_set1_ps(t)));
        auto width = [&](float z) {
            float u = positive((z-left.x)/(right.x-left.x));
            if (u>1) u=1;
            return left.y*(1-u)+right.y*u;
        };
        float w0 = width(p[2]), w1 = width(q[2]);
        if ((w0<p[0] && w1<q[0]) || (p[0]<-w0 && q[0]<-w1)) continue;
        auto d = _mm_sub_ps(q,p);
        float length = UnkV_SafeSqrt(UnkV_Dot3(d,d))[0];
        Unk_Segment3 line = {{p[0],p[1],p[2]}, {q[0],q[1],q[2]}};
        Unk_Segment3 edge = {{w0,p[1],p[2]}, {w1,q[1],q[2]}};
        float u,v;
        float inside = length;
        if (sub_08666a0(edge,line,&u,&v)) inside -= length*(p[0]<w0 ? 1-v:v);
        edge.m_p0.x = -w0;
        edge.m_p1.x = -w1;
        if (sub_08666a0(edge,line,&u,&v)) inside -= length*(p[0]<-w0 ? v:1-v);
        result += inside;
    }
    return result;
}
