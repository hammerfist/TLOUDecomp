// gamelib/ndphys [I] TU 1007, 0x97e410..0x982437, 20 functions, no path.
// [V] Called by rope/rope2.cpp at 0x94bb25, 0x94be69. Agent phys8.
// [I] Particle distances, fixed ends, bending and collision constraints.
#include "unk/ndphys.h"
#include "unk/msg.h"
#include <math.h>

__m128 g_16e4410, g_16e4420;
bool g_16e4430, g_16e4431;
float g_1520ad0 = 0.0003f;
float g_1520ad4 = 0.985f;
float g_1520adc = 1.0f;
float g_1520ae0 = 0.1f;
bool g_1520ae4 = true;
float g_1520ae8 = 0.75f;

void sub_097ee20(Unk_Rope2*, uint32_t, uint32_t);
void sub_097faf0(Unk_Rope2*, uint32_t, uint32_t, float);
void sub_097ff60(Unk_Rope2*, uint32_t, uint32_t);
Unk_Vec4 sub_0980d80(Unk_Rope2*, uint32_t, uint32_t, const uint32_t*);
uint32_t sub_0981960(Unk_Rope2*, uint32_t, uint32_t, const __m128*,
                     uint32_t*, uint32_t*, uint32_t**, uint32_t*);
void sub_0981aa0(Unk_Rope2*, uint32_t, const __m128*);
void sub_0981cd0(Unk_Rope2*, uint32_t, uint32_t, const __m128*);
void sub_0981df0(Unk_Rope2*, uint32_t, uint32_t, uint32_t, const __m128*);
void sub_0981ff0(Unk_Rope2*, uint32_t, uint32_t, uint32_t, const __m128*, const __m128*);

namespace {
inline __m128 Point(__m128 v) { return _mm_blend_ps(v,_mm_set1_ps(1),8); }
inline __m128 Square(__m128 v) { return _mm_mul_ps(v,v); }
inline __m128 Motion2(__m128 v, __m128 original)
{
    return Square(_mm_blend_ps(_mm_sub_ps(v,original),_mm_setzero_ps(),8));
}
inline float Sum3(__m128 v) { return v[2] + (v[0]+v[1]); }
inline bool Fixed(const Unk_Rope2* rope, uint32_t i) { return (rope->flags[i] & 1) != 0; }

// For non-neighbours the coarser passes enforce the maximum spacing only.
template<bool pinned, bool coarse>
inline __m128 Project(Unk_Rope2* rope, uint32_t i, uint32_t j)
{
    __m128 a = rope->positions[i], b = rope->positions[j];
    __m128 span = _mm_set1_ps(rope->distances[j] - rope->distances[i]);
    if (pinned) span = UnkV_Abs(span);
    __m128 d = _mm_sub_ps(b,a);
    __m128 n = UnkV_Dot3(d,d);
    __m128 scale = _mm_set1_ps(g_1520ad4);
    if (coarse && __builtin_abs((int32_t)(j-i)) > 1 &&
        _mm_movemask_ps(_mm_cmple_ps(UnkV_SafeSqrt(n),_mm_mul_ps(span,scale))) == 15)
        return _mm_setzero_ps();
    __m128 direction = UnkV_NormalizeOr(d,n,g_16e4420);
    if (pinned) {
        __m128 result = _mm_add_ps(a,_mm_mul_ps(_mm_mul_ps(direction,span),scale));
        rope->positions[j] = result;
        return Motion2(result,b);
    }

    __m128 mid = _mm_mul_ps(_mm_add_ps(Point(a),Point(b)),_mm_set1_ps(0.5f));
    __m128 delta = _mm_mul_ps(direction,_mm_set1_ps(0.5f));
    delta = _mm_mul_ps(_mm_mul_ps(delta,span),scale);
    __m128 right = _mm_add_ps(mid,delta), left = _mm_sub_ps(mid,delta);
    rope->positions[j] = right;
    rope->positions[i] = left;
    return _mm_add_ps(Motion2(left,a),Motion2(right,b));
}
}

// @func 0x0097e410
Unk_Vec4 sub_097e410(Unk_Rope2* rope, uint32_t i, uint32_t j)
{
    return Project<true,false>(rope,i,j);
}

// @func 0x0097e500
Unk_Vec4 sub_097e500(Unk_Rope2* rope, uint32_t i, uint32_t j)
{
    return Project<false,false>(rope,i,j);
}

// @func 0x0097e620
Unk_Vec4 sub_097e620(Unk_Rope2* rope, uint32_t i, uint32_t j)
{
    return Project<false,true>(rope,i,j);
}

// @func 0x0097e7a0
Unk_Vec4 sub_097e7a0(Unk_Rope2* rope, uint32_t i, uint32_t j)
{
    return Project<true,true>(rope,i,j);
}

// @func 0x0097e8e0
Unk_Vec4 sub_097e8e0(Unk_Rope2* rope, uint32_t i)
{
    return sub_0950390(rope->contacts+i,rope->positions+i,rope->radius);
}

// @func 0x0097ecd0
void sub_097ecd0(Unk_Rope2* rope, uint32_t first, uint32_t last)
{
    for (uint32_t i = first; i < last; ++i) {
        sub_097e410(rope,i,i+1);
        sub_097e8e0(rope,i+1);
    }
}

// @func 0x0097e920
void sub_097e920(Unk_Rope2* rope, uint32_t first, uint32_t last, float step)
{
    if (g_16e4431 && !Fixed(rope,last)) {
        ScopedTempAllocator temp("",0,"");
        uint32_t n = last-first+1;
        auto initial = new __m128[n];
        // [V 0x97e990] Source is the start of the array even when first is nonzero.
        __builtin_memcpy(initial,rope->positions,n*sizeof(__m128));
        sub_097ecd0(rope,first,last);
        __m128 dt = _mm_set1_ps(step);
        sub_094e880(rope,first,last,&dt,initial);
        return;
    }
    sub_097ee20(rope,first,last);
    __m128 dt = _mm_set1_ps(step);
    sub_094e390(rope,first,last,&dt);
    if (g_16e4430 && first < last && !Fixed(rope,last))
        sub_097ecd0(rope,first,last);
}

// @func 0x0097ee20
void sub_097ee20(Unk_Rope2* rope, uint32_t first, uint32_t last)
{
    float scale = Fixed(rope,first) && Fixed(rope,last) ? g_1520adc : g_1520ae0;
    if (scale > 0) {
        sub_097f9e0(rope,first,last);
        sub_097faf0(rope,first,last,scale);
    }
    uint32_t iterations = (uint32_t)(int64_t)(float(last-first) * rope->iterationScale) + 5;
    if (!iterations) return;
    float threshold = (rope->distances[last]-rope->distances[first]) * g_1520ad0;
    for (uint32_t pass = 0; pass < iterations; ++pass) {
        sub_097ff60(rope,first,last);
        __m128 error = _mm_setzero_ps();
        if (!Fixed(rope,first)) {
            error += sub_097e500(rope,first,first+1).m;
            error += sub_097e8e0(rope,first).m;
        } else {
            error += sub_097e410(rope,first,first+1).m;
        }
        for (uint32_t i = first+1; i < last-1; ++i) {
            error += sub_097e500(rope,i,i+1).m;
            error += sub_097e8e0(rope,i).m;
        }
        sub_097ff60(rope,last,first);
        if (!Fixed(rope,last)) {
            error += sub_097e500(rope,last-1,last).m;
            error += sub_097e8e0(rope,last).m;
        } else {
            error += sub_097e410(rope,last,last-1).m;
        }
        error += sub_097e8e0(rope,last-1).m;
        for (int32_t i = last-2; i > (int32_t)first; --i) {
            error += sub_097e500(rope,i,i+1).m;
            error += sub_097e8e0(rope,i+1).m;
        }
        error += sub_097e8e0(rope,first+1).m;
        if (!Fixed(rope,first)) error += sub_097e8e0(rope,first).m;
        if (threshold*threshold > Sum3(error)) break;
    }
}

// @func 0x0097f8b0
void sub_097f8b0(Unk_Rope2*, uint32_t, uint32_t) {}

// @func 0x0097f8c0
void sub_097f8c0(Unk_Rope2* rope)
{
    float dt = rope->step[0];
    float angle = rope->anglePerUnit * rope->spacing;
    rope->bendLimit = sinf(angle < 1.57079637f ? angle : 1.57079637f) * rope->spacing;
    uint32_t n = rope->count;
    if (n != 1) {
        uint32_t i = 0;
        do {
            while (i < n && (rope->flags[i] & 3)) ++i;
            if (i == n) break;
            uint32_t first = i ? i-1 : 0;
            if (i <= 1) i = 1;
            while (i < n && !(rope->flags[i] & 3)) ++i;
            if (i == n) i = first < n-1 ? n-1 : n;
            if (i > first && i < n) {
                sub_097e920(rope,first,i,dt);
                n = rope->count;
            }
        } while (i < n-1);
    }
    sub_094e990(rope,0,n-1);
}

// @func 0x0097f9e0
void sub_097f9e0(Unk_Rope2* rope, uint32_t first, uint32_t last)
{
    if (!Fixed(rope,first)) sub_097e8e0(rope,first);
    for (uint32_t i = first+1; i < last-1; ++i)
        sub_097e8e0(rope,i);
    if (!Fixed(rope,last)) sub_097e8e0(rope,last);
}

// @func 0x0097faf0
void sub_097faf0(Unk_Rope2* rope, uint32_t first, uint32_t last, float scale)
{
    uint32_t span = last-first;
    float threshold = (rope->distances[last]-rope->distances[first]) * g_1520ad0;
    ScopedTempAllocator temp("",0,"");
    auto initial = new __m128[span+1];
    __builtin_memcpy(initial,rope->positions+first,(span+1)*sizeof(__m128));
    uint32_t* a = new uint32_t[2*span];
    uint32_t* b = a+span;
    uint32_t* strides = a;
    uint32_t widest = 0, count = 0, prev = first;
    if (g_1520ae4) {
        for (uint32_t i = first+1; i < last; ++i) {
            if (rope->flags[i] & 4) {
                uint32_t length = i-prev;
                if (length > widest) widest = length;
                strides[count++] = length;
                prev = i;
            }
        }
    }
    strides[count++] = last-prev;
    if (last-prev > widest) widest = last-prev;
    if (count == 1)
        widest = sub_0981960(rope,first,last,initial,a,b,&strides,&count);
    while (widest >= 2) {
        uint32_t passes = (uint32_t)(int64_t)((float(span)/float(widest))*scale);
        for (uint32_t i = 0; i < passes; ++i) {
            Unk_Vec4 error = sub_0980d80(rope,first,last,strides);
            if (threshold*threshold > Sum3(error.m)) break;
        }
        widest = sub_0981960(rope,first,last,initial,a,b,&strides,&count);
    }
}

// @func 0x0097ff60
void sub_097ff60(Unk_Rope2* rope, uint32_t first, uint32_t last)
{
    if (rope->stiffness == 0) return;
    __m128 weight = _mm_mul_ps(_mm_mul_ps(_mm_set1_ps(rope->stiffness),rope->step),_mm_set1_ps(30));
    int32_t step = (int32_t)(last-first) > 0 ? 1 : -1;
    int32_t n = (int32_t)(last-first) * step;
    if (Fixed(rope,first)) {
        int32_t outside = first-step;
        if (outside >= 0 && (uint32_t)outside < rope->count)
            sub_0981cd0(rope,outside,first,&weight);
        if (n >= 2 && !Fixed(rope,first+2*step))
            sub_0981df0(rope,first,first+step,first+2*step,&weight);
    } else if (n >= 2 && !Fixed(rope,first+2*step)) {
        sub_0981aa0(rope,first+step,&weight);
    }

    for (int32_t i = 2; i < n-1; ++i)
        sub_0981aa0(rope,first+i*step,&weight);

    if (Fixed(rope,last)) {
        if (n >= 2 && !Fixed(rope,last-2*step))
            sub_0981df0(rope,last,last-step,last-2*step,&weight);
        int32_t outside = last+step;
        if (outside >= 0 && (uint32_t)outside < rope->count)
            sub_0981cd0(rope,outside,last,&weight);
    } else if (n >= 2 && !Fixed(rope,last-2*step)) {
        sub_0981aa0(rope,last-step,&weight);
    }
}

// @func 0x00980d80
Unk_Vec4 sub_0980d80(Unk_Rope2* rope, uint32_t first, uint32_t last, const uint32_t* strides)
{
    uint32_t i = first+strides[0];
    __m128 error = _mm_setzero_ps();
    if (Fixed(rope,first)) {
        error += sub_097e7a0(rope,first,i).m;
    } else {
        error += sub_097e620(rope,first,i).m;
        error += sub_097e8e0(rope,first).m;
    }
    uint32_t k = 1;
    uint32_t j = i+strides[k];
    while (j < last) {
        error += sub_097e620(rope,i,j).m;
        error += sub_097e8e0(rope,i).m;
        i = j;
        j += strides[++k];
    }
    if (Fixed(rope,j)) {
        error += sub_097e7a0(rope,j,i).m;
    } else {
        error += sub_097e620(rope,i,j).m;
        error += sub_097e8e0(rope,j).m;
    }
    error += sub_097e8e0(rope,i).m;
    j = i-strides[--k];
    while (j > first) {
        error += sub_097e620(rope,j,i).m;
        error += sub_097e8e0(rope,i).m;
        i = j;
        j -= strides[--k];
    }
    error += sub_097e8e0(rope,i).m;
    if (!Fixed(rope,j)) error += sub_097e8e0(rope,j).m;
    return error;
}

// @func 0x00981960
uint32_t sub_0981960(Unk_Rope2* rope, uint32_t first, uint32_t last, const __m128* initial,
                     uint32_t* a, uint32_t* b, uint32_t** current, uint32_t* outCount)
{
    const uint32_t* src = *current;
    uint32_t* dst = src == a ? b : a;
    uint32_t count = 0, widest = 0, i = first;
    do {
        uint32_t length = *src++;
        uint32_t end = i+length;
        if (length >= 2) {
            uint32_t half = length/2;
            dst[count++] = half;
            uint32_t mid = i+half;
            const auto s = rope->distances;
            float t = (s[mid]-s[i]) / (s[end]-s[i]);
            auto p = rope->positions;
            p[mid] += _mm_mul_ps(_mm_sub_ps(p[i],initial[i-first]),_mm_set1_ps(t));
            p[mid] += _mm_mul_ps(_mm_sub_ps(p[end],initial[end-first]),_mm_set1_ps(1-t));
            length -= half;
        }
        dst[count++] = length;
        if (length > widest) widest = length;
        i = end;
    } while (i < last);
    *current = dst;
    *outCount = count;
    return widest;
}

namespace {
template<bool pinned>
inline void Bend(Unk_Rope2* rope, uint32_t a, uint32_t mid, uint32_t b, __m128 weight)
{
    auto p = rope->positions;
    __m128 zero = _mm_setzero_ps();
    __m128 delta = p[b]-p[a];
    __m128 n = UnkV_Dot3(delta,delta);
    __m128 length = UnkV_SafeSqrt(n);
    if (__FLT_EPSILON__ >= length[0]) return;
    __m128 axis = UnkV_NormalizeOr(delta,n,zero);
    __m128 along = UnkV_Dot3(p[mid]-p[a],axis);
    __m128 offset = p[mid] - (p[a] + axis*along);
    __m128 offset2 = UnkV_Dot3(offset,offset);
    __m128 height = UnkV_SafeSqrt(offset2);
    if (pinned ? rope->bendLimit > height[0] : rope->bendLimit >= height[0]) return;

    __m128 remaining = length-along;
    if (_mm_movemask_ps(_mm_cmple_ps(remaining,height*_mm_set1_ps(0.2f))) == 15) {
        __m128 push = axis*((zero-remaining)+height);
        if (!pinned) p[a] -= push;
        p[b] += push;
        return;
    }
    __m128 direction = UnkV_NormalizeOr(offset,offset2,zero);
    __m128 divisor = Square(along)+Square(length);
    if (!pinned) divisor += Square(remaining);
    __m128 correction = length*((height-_mm_set1_ps(rope->bendLimit))*weight);
    __m128 move = direction*(correction*UnkV_RecipNR(divisor));
    __m128 middleMove = length*(zero-move);
    __m128 endMove = along*move;
    if (!pinned) p[a] += (zero-middleMove)-endMove;
    p[mid] += middleMove;
    p[b] += endMove;
}
}

// @func 0x00981aa0
void sub_0981aa0(Unk_Rope2* rope, uint32_t i, const __m128* weight)
{
    Bend<false>(rope,i-1,i,i+1,*weight);
}

// @func 0x00981cd0
void sub_0981cd0(Unk_Rope2* rope, uint32_t outside, uint32_t anchor, const __m128* weight)
{
    int32_t step = anchor-outside;
    __m128 scale = _mm_set1_ps(g_1520ae8);
    sub_0981ff0(rope,outside,anchor,anchor+step,weight,&scale);
    int32_t second = anchor+2*step;
    if (second < 0 || (uint32_t)second >= rope->count || Fixed(rope,second)) return;

    float distance = float(step)*(rope->distances[second]-rope->distances[anchor]);
    float spacing = rope->spacing;
    __m128 factor = _mm_set1_ps((spacing+spacing+0.01f)-distance)*UnkV_RecipNR(_mm_set1_ps(spacing));
    scale = _mm_set1_ps(g_1520ae8)*factor;
    sub_0981ff0(rope,outside,anchor,second,weight,&scale);
}

// @func 0x00981df0
void sub_0981df0(Unk_Rope2* rope, uint32_t a, uint32_t mid, uint32_t b, const __m128* weight)
{
    Bend<true>(rope,a,mid,b,*weight);
}

// @func 0x00981ff0
void sub_0981ff0(Unk_Rope2* rope, uint32_t a, uint32_t mid, uint32_t b,
                 const __m128* weight, const __m128* scale)
{
    auto p = rope->positions;
    __m128 zero = _mm_setzero_ps();
    __m128 u = p[mid]-p[a];
    __m128 u2 = UnkV_Dot3(u,u);
    if (__FLT_EPSILON__ >= UnkV_SafeSqrt(u2)[0]) return;
    __m128 v = p[b]-p[mid];
    __m128 v2 = UnkV_Dot3(v,v);
    __m128 length = UnkV_SafeSqrt(v2);
    if (__FLT_EPSILON__ >= length[0]) return;
    u = UnkV_NormalizeOr(u,u2,zero);
    v = UnkV_NormalizeOr(v,v2,zero);
    __m128 cosine = UnkV_Dot3(u,v);
    __m128 perpendicular = v-u*cosine;
    __m128 n = UnkV_Dot3(perpendicular,perpendicular);
    __m128 sine = UnkV_SafeSqrt(n);
    if (0.0001f > sine[0]) return;
    float angle = atan2f(sine[0],cosine[0]);
    float maxAngle = __builtin_fabsf(rope->distances[b]-rope->distances[mid]) * rope->anglePerUnit;
    if (angle <= maxAngle) return;
    __m128 dir = UnkV_NormalizeOr(perpendicular,n,zero);
    __m128 factor = *weight * *scale;
    if (!Fixed(rope,a)) factor *= _mm_set1_ps(0.5f);
    __m128 limit = _mm_set1_ps(maxAngle);
    __m128 adjusted = limit+(_mm_set1_ps(angle)-limit)*(_mm_set1_ps(1)-factor);
    __m128 s, c;
    for (int i = 0; i < 4; ++i) s[i] = sinf(adjusted[i]);
    for (int i = 0; i < 4; ++i) c[i] = cosf(adjusted[i]);
    rope->positions[b] = (length*s)*dir + ((length*c)*u + rope->positions[mid]);
}

// @func 0x00982410
void sub_0982410()
{
    g_16e4410 = _mm_set1_ps(1.0f);
    g_16e4420 = _mm_setr_ps(0,-1,0,-1);
}
