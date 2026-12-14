// TU 998, 0x973ad0 to 0x974d81, 10 functions. Path unknown. Reconstructed by pending8.

#include "unk/gl-998.h"

using Hull = Unk_IkHull;
using Vec = Unk_Vec4;

static float& low(Hull* h) { return ((float*)h->pad_408)[0]; }
static float& high(Hull* h) { return ((float*)h->pad_408)[1]; }
static __m128* planes(Hull* h) { return (__m128*)h->pad_000; }
static float dot(__m128 a, __m128 b)
{
    __m128 v = a*b;
    return v[0] + v[1] + v[2];
}
static float root(float x)
{
    if (!(x >= __FLT_MIN__)) return 0.f;
    float r = _mm_cvtss_f32(_mm_rsqrt_ss(_mm_set_ss(x)));
    return x * (r + r*.5f*(1.f - r*r*x));
}

static float angle(__m128 from, __m128 to)
{
    float a = __builtin_atan2f(from[2], from[0]);
    float turn = __builtin_atan2f(to[2], to[0]) - a;
    if (turn < -3.14159274f) turn += 6.28318548f;
    else if (turn > 3.14159274f) turn -= 6.28318548f;
    return turn;
}

// @func 0x00973ad0
void sub_0973ad0(Hull* h)
{
    h->m_400 = h->m_numPts = 0;
    low(h) = high(h) = 0.f;
}

// @func 0x00973ae0
void sub_0973ae0(Hull* h, const Vec* points, U32 count, const Vec* margin)
{
    sub_0973ad0(h);
    sub_0973b00(h, points, count, margin);
}

// @func 0x00973b00
void sub_0973b00(Hull* h, const Vec* points, U32 count, const Vec* margin)
{
    sub_0973ad0(h);
    if (!count)
        return;
    I32 remaining = count > 32 ? 32 : I32(count);
    I32 candidates[32], order[32], used = 0;
    I32 first = 0;
    for (I32 i = 0; i < remaining; ++i) {
        candidates[i] = i;
        if (points[i].m[0] < points[first].m[0])
            first = i;
    }
    I32 selected = first;
    __m128 start = points[first].m;
    __m128 direction = _mm_setr_ps(0,0,1,0);
    float limit = -3.14159274f;
    while (remaining) {
        I32 prev = selected;
        I32 index = candidates[prev];
        order[used++] = index;
        candidates[prev] = candidates[--remaining];
        __m128 current = points[index].m;
        selected = -1;
        float best = limit;
        for (I32 i = 0; i < remaining; ++i) {
            __m128 delta = points[candidates[i]].m - current;
            if (!(dot(delta, delta) > __FLT_EPSILON__))
                continue;
            float turn = angle(direction, delta);
            if (turn < 0.f && turn > best) {
                best = turn;
                selected = i;
            }
        }
        if (selected < 0)
            break;
        __m128 next = points[candidates[selected]].m;
        direction = next - current;
        if (prev != first) {
            __m128 closing = start - next;
            if (!(dot(closing, closing) > __FLT_EPSILON__))
                break;
            limit = angle(direction, closing);
            if (limit >= 1.57079637f)
                limit -= 6.28318548f;
            else if (limit >= 0.f)
                break;
        }
    }
    h->m_numPts = used;
    for (I32 i = 0; i < used; ++i)
        h->m_pts[i] = points[order[i]];
    Vec* previous = h->m_pts + used - 1;
    for (I32 i = 0; i < used; ++i) {
        sub_0974270(h, previous, h->m_pts + i);
        previous = &h->m_pts[i];
    }
    low(h) = __FLT_MAX__;
    high(h) = -__FLT_MAX__;
    for (I32 i = 0; i < used; ++i) {
        float y = h->m_pts[i].m[1];
        low(h) = low(h) < y ? low(h) : y;
        high(h) = high(h) > y ? high(h) : y;
    }
    low(h) -= margin->m[0];
    high(h) += margin->m[0];
}

// @func 0x00974270
void sub_0974270(Hull* h, const Vec* from, const Vec* to)
{
    __m128 d = to->m - from->m;
    __m128 n = _mm_setr_ps(-d[2], 0, d[0], 0);
    float sq = dot(n, n);
    if (root(sq) > __FLT_EPSILON__) {
        float r = _mm_cvtss_f32(_mm_rsqrt_ss(_mm_set_ss(sq)));
        n *= _mm_set1_ps(r + .5f*r*(1.f - r*r*sq));
        n[3] = -dot(from->m, n);
        planes(h)[h->m_400++] = n;
    }
}

// @func 0x00974380
bool sub_0974380(Hull* h, const Vec* p)
{
    if (h->m_numPts < 3 || p->m[1] > high(h) || p->m[1] < low(h))
        return false;
    for (U32 i = 0; i < h->m_400; ++i) {
        __m128 plane = planes(h)[i];
        if (dot(p->m, plane) + plane[3] > 0.f)
            return false;
    }
    // Both the loop fallthrough and all early exits reach xor eax,eax at 0x974405.
    return false;
}

static __m128 segment(__m128 p, __m128 a, __m128 b)
{
    __m128 edge = b - a;
    float sq = dot(edge, edge);
    sq = sq > __FLT_MIN__ ? sq : __FLT_MIN__;
    float inv = _mm_cvtss_f32(_mm_rcp_ss(_mm_set_ss(sq)));
    inv += inv * (1.f - sq*inv);
    float t = dot(p - a, edge)*inv;
    return a + edge * _mm_set1_ps(t < 1.f ? (t > 0.f ? t : 0.f) : 1.f);
}

// @func 0x00974410
Vec sub_0974410(Hull* h, const Vec& point)
{
    __m128 p = point.m, best = p;
    U32 count = h->m_numPts;
    if (!count)
        return point;
    if (count == 1)
        best = h->m_pts[0].m;
    else if (count == 2)
        best = segment(p, h->m_pts[0].m, h->m_pts[1].m);
    else {
        float minSq = __FLT_MAX__;
        __m128 a = h->m_pts[count - 1].m;
        a[1] = 0.f;
        for (U32 i = 0; i < count; ++i) {
            __m128 b = h->m_pts[i].m;
            b[1] = 0.f;
            __m128 closest = segment(p, a, b);
            __m128 delta = p - closest;
            float sq = dot(delta, delta);
            if (sq < minSq) {
                minSq = sq;
                best = closest;
            }
            a = b;
        }
    }
    best[1] = best[1] < low(h) ? low(h) : (best[1] > high(h) ? high(h) : p[1]);
    return best;
}

// @func 0x00974640
bool sub_0974640(Hull* h, Vec* p)
{
    *p = sub_0974410(h, *p);
    return true;
}

// @func 0x00974860
Vec sub_0974860(Hull* h, const Vec& p)
{
    __m128 delta = sub_0974410(h, p).m - p.m;
    return _mm_set1_ps(root(dot(delta, delta)));
}

// @func 0x00974af0
Vec sub_0974af0(Hull* h, const Vec& p)
{
    return _mm_setzero_ps() - sub_0974860(h, p).m;
}
// Single ret.

// @func 0x00974d80
void sub_0974d80() {}
