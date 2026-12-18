// TU 999, 0x974d90 to 0x97547b, 4 functions. Path unknown. Reconstructed by pending8.

#include "unk/gl-999.h"

using Vec = Unk_Vec4;

static __m128 forward(__m128 q)
{
    float x = q[0], y = q[1], z = q[2], w = q[3];
    return _mm_setr_ps(2*(x*z+w*y), 2*(y*z-w*x), 1-2*(x*x+y*y), 2*(y*z-w*x));
}

static float dot(__m128 a, __m128 b)
{
    __m128 m = a * b;
    return m[0] + m[1] + m[2];
}

static float turn(__m128 q, __m128 direction)
{
    float x = q[0], y = q[1], z = q[2], w = q[3];
    __m128 right = _mm_setr_ps(1-2*(y*y+z*z), 2*(x*y+w*z), 2*(x*z-w*y), 0);
    float cosAngle = dot(forward(q), direction);
    float angle = __builtin_acosf(cosAngle <= 1.f ? (cosAngle > -1.f ? cosAngle : -1.f) : 1.f);
    return (dot(right, direction) < 0.f ? -angle : angle) * 57.29578f;
}

// @func 0x00974d90
float sub_0974d90(Character* p, const Vec& rotation)
{
    __m128 direction = forward(rotation.m);
    direction[1] = direction[3] = 0.f;
    return turn(_mm_loadu_ps((float*)((U8*)p + 0x120)), direction);
}

// @func 0x00974f40
void sub_0974f40(Vec* out, Character* p)
{
    __m128 d = sub_086a770((const Unk_NavCharacter*)p).m - _mm_loadu_ps((float*)((U8*)p + 0x110));
    d[1] = d[3] = 0.f;
    float length2 = dot(d, d);
    if (length2 > 1.e-30f) {
        float inv = _mm_cvtss_f32(_mm_rsqrt_ss(_mm_set_ss(length2)));
        inv += inv * .5f * (1.f - inv * inv * length2);
        out->m = d * _mm_set1_ps(inv);
    } else {
        out->m = forward(_mm_loadu_ps((float*)((U8*)p + 0x120)));
    }
}

// @func 0x00975050
float sub_0975050(Character* p, const void* info)
{
    if (!(((const U8*)info)[0x18] & 1))
        return sub_0974d90(p, *(const Vec*)info);
    __m128 rotation = _mm_loadu_ps((float*)((U8*)p + 0x120));
    Vec direction;
    sub_0974f40(&direction, p);
    return turn(rotation, direction.m);
}

// @func 0x00975430
bool sub_0975430(Character* p, const void* info)
{
    auto* settings = (U8*)sub_086a4d0(p);
    // Q14: Use a common result for the flag and the unordered distance comparison.
    bool result = false;
    if (*(const U32*)((const U8*)info + 0x10) ||
        !(__builtin_fabsf(sub_0975050(p, info)) >= *(float*)(settings + 8)))
        result = true;
    return result;
}
