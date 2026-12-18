// TU 746, 0x7538a0 to 0x754e51, 21 functions. Path unknown. Reconstructed by pending8.

#include "unk/gl-746.h"

using CameraCurve = Unk_Camera8440;
using Vec = Unk_Vec4;

static __m128 xy(float x, float y) { return _mm_setr_ps(x, y, 0.f, y); }

static __m128 tangent(float angle, float length)
{
    float radians = angle * .01745329238474369f;
    float c = sub_1085fb0(radians, 1, 0);
    float s = sub_1085fb0(radians, 0, 0);
    return xy(c, s) * _mm_set1_ps(length);
}

// @func 0x007538a0
float sub_07538a0(void* points, float start, float end)
{
    return sub_0c6ecd0(sub_07538c0, points, 3, start, end);
}

// @func 0x007538c0
float sub_07538c0(void* context, float t)
{
    auto* p = (CurvePoint*)context;
    // Length of the cubic Bezier derivative, computed on splatted vectors [V 0x7538df..0x753982].
    __m128 T = _mm_set1_ps(t);
    __m128 T2 = T * T;
    __m128 U = _mm_set1_ps(1.f) - T;
    __m128 d = U * U * ((p[1] - p[0]) * _mm_set1_ps(3.f))
             + U * (T * ((p[2] - p[1]) * _mm_set1_ps(6.f)));
    d = T2 * ((p[3] - p[2]) * _mm_set1_ps(3.f)) + d;
    // Q14: swapped-pair dot form (vaddps operand order, 0x75393f).
    return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3P(d, d)));
}

// @func 0x00753990
void sub_0753990(void* settings, EntitySpawner* spawner)
{
    if (!spawner)
        return;
    auto* table = *(Unk_EntityDbTable**)((U8*)spawner + 0x68);
    if (!table)
        return;
    const U32 keys[] = {
        0x23a0dad1,0x2761c766,0x65b3a416,0x29dac0aa,0xb99a6e56,0x7c06445b,0x5a15474a,0x167c23f6,
        0x82f45382,0x86354e35,0x361bc929,0x5631dc42,0x8b520b7d,0xfc3f85af,0xa76ef507,0x38f5c55c,
        0xee01779a,0x20cfb3bb,0xf8b9477b,0xfc785acc,0x3f556e22,0x733c0a9e,0x253e5576,0xf8bc45f9,
        0x3b2187aa,0x7748e316
    };
    float* dest = (float*)settings;
    for (U32 i = 0; i < 26; ++i)
        if (auto* property = sub_079ea80(table, keys[i]))
            dest[i] = sub_079ebe0(property, &dest[i]);
}

// @func 0x00753e50
Unk_Camera8440::Unk_Camera8440()
    : field_00(nullptr), field_08(nullptr), field_110(1.f), field_114(0), field_118(0)
{}

// @func 0x00753e70
void sub_0753e70(void* self, void* settings, void* backup)
{
    auto* curve = (CameraCurve*)self;
    curve->field_00 = settings;
    curve->field_08 = backup;
    curve->sub_0753eb0();
}

// @func 0x00753eb0
void Unk_Camera8440::sub_0753eb0()
{
    if (field_00) {
        sub_0753f30(this, (DoubleCubic*)pad_10);
        sub_07541d0(this, (DoubleCubic*)(pad_10 + 0x80));
    }
}

// @func 0x00753ef0
void Unk_Camera8440::sub_0753ef0(I64 delta, uintptr_t lo, uintptr_t hi)
{
    auto relocate = [=](void*& ptr) {
        uintptr_t address = uintptr_t(ptr);
        if (address && address >= lo && address < hi)
            ptr = (void*)(address + delta);
    };
    relocate(field_00);
    relocate(field_08);
}

// @func 0x00753f30
void sub_0753f30(CameraCurve* curve, DoubleCubic* c)
{
    auto* f = (float*)curve->field_00;
    float scale = curve->field_110;
    c->p[0] = xy(f[0], f[1]) * _mm_set1_ps(scale);
    c->p[1] = c->p[0] + tangent(f[2], f[3]*scale);
    c->p[3] = xy(f[8], f[9]) * _mm_set1_ps(scale);
    c->p[2] = c->p[3] - tangent(f[10], f[11]*scale);
    c->p[4] = c->p[3] + tangent(f[10], f[12]*scale);
    c->p[6] = xy(f[18], f[19]) * _mm_set1_ps(scale);
    c->p[5] = c->p[6] - tangent(f[20], f[21]*scale);
    c->length[0] = sub_07538a0(c->p, 0.f, 1.f);
    c->length[1] = sub_07538a0(c->p + 3, 0.f, 1.f);
}

// @func 0x007541d0
void sub_07541d0(CameraCurve* curve, DoubleCubic* c)
{
    auto* f = (float*)curve->field_00;
    c->p[0] = xy(-f[5], f[4]);
    c->p[1] = c->p[0] + tangent(f[6], f[7]);
    c->p[3] = xy(-f[14], f[13]);
    c->p[2] = c->p[3] - tangent(f[15], f[16]);
    c->p[4] = c->p[3] + tangent(f[15], f[17]);
    c->p[6] = xy(-f[23], f[22]);
    c->p[5] = c->p[6] - tangent(f[24], f[25]);
    c->length[0] = c->length[1] = 0.f;
}

// @func 0x00754420
float sub_0754420(void* points, float* remaining, float length, float from, float distance)
{
    if (remaining)
        *remaining = 0.f;
    if (length == 0.f || distance == 0.f)
        return from;
    float step = distance / length;
    float twice = step + step;
    float target = __builtin_fabsf(distance);
    float tolerance = .001f * target;
    float t, error;
    U32 attempt = 0;
    do {
        t = from + step;
        if (t > 1.f || t < 0.f) {
            t = t > 1.f ? 1.f : 0.f;
            attempt = 5;
        }
        float arc = from < t ? sub_07538a0(points, from, t) : sub_07538a0(points, t, from);
        error = target - arc;
        if (error * error <= tolerance * tolerance)
            break;
        if (arc > 0.f)
            step *= target / arc;
        else if (t == 0.f || t == 1.f)
            break;
        else
            step = twice;
    } while (++attempt < 5);
    if (remaining && error > 0.f && (t == 0.f || t == 1.f))
        *remaining = distance > 0.f ? error : -error;
    if (g_163a3e8 && attempt <= 5 && attempt > g_163a3ec)
        g_163a3ec = attempt;
    return t;
}

static float unit(float t) { return t > 0.f ? (t < 1.f ? t : 1.f) : 0.f; }

// @func 0x00754610
float sub_0754610(void* self, float t, float distance)
{
    auto* c = (DoubleCubic*)((CameraCurve*)self)->pad_10;
    t = unit(t);
    float left;
    if (t > .5f) {
        float v = sub_0754420(c->p + 3, &left, c->length[1], 2.f*(t - .5f), distance);
        if (v == 0.f && left != 0.f)
            return .5f * sub_0754420(c->p, nullptr, c->length[0], 1.f, left);
        return .5f + .5f*v;
    }
    float v = sub_0754420(c->p, &left, c->length[0], 2.f*t, distance);
    if (v == 1.f && left != 0.f)
        return .5f + .5f * sub_0754420(c->p + 3, nullptr, c->length[1], 0.f, left);
    return .5f*v;
}

static Vec sample(const DoubleCubic* c, float t, bool cubic)
{
    t = unit(t);
    const CurvePoint* p = c->p;
    if (t > .5f) {
        p += 3;
        t -= .5f;
    }
    t += t;
    if (!cubic)
        return p[0] + (p[3] - p[0]) * _mm_set1_ps(t);
    float u = 1.f - t;
    // Scale the control points first, then apply each weight in the original order.
    const auto three=_mm_set1_ps(3.f);
    auto a=p[0]*_mm_set1_ps(u*u*u);
    auto b=_mm_set1_ps(t)*(_mm_set1_ps(u*u)*(three*p[1]));
    auto d=_mm_set1_ps(t*t)*(_mm_set1_ps(u)*(three*p[2]));
    return (p[3]*_mm_set1_ps(t*t*t))+((a+b)+d);
}

// @func 0x00754a00
Vec Unk_Camera8440::sub_0754a00(float t) const
{
    return sample((const DoubleCubic*)pad_10, t, true);
}

// @func 0x00754af0
Vec sub_0754af0(void* self, float t)
{
    auto* curve = (CameraCurve*)self;
    return sample((DoubleCubic*)(curve->pad_10 + 0x80), t, ((U8*)curve->field_00)[0x68] != 0);
}

// @func 0x00754c20
Vec sub_0754c20(void* self, const Vec& origin, const Vec& x, const Vec& y, float t)
{
    Vec v = sub_0754af0(self, t);
    return origin.m + _mm_set1_ps(v.m[1]) * y.m + _mm_set1_ps(v.m[0]) * x.m;
}

// @func 0x00754d70
void sub_0754d70(CameraCurve* curve)
{
    if (curve->field_08)
        __builtin_memcpy(curve->field_08, curve->field_00, 0x6c);
    curve->sub_0753eb0();
}

// @func 0x00754de0
Vec sub_0754de0(const Vec& v, const Vec&, const Vec& x, const Vec& y)
{
    return _mm_set1_ps(v.m[0]) * x.m + _mm_set1_ps(v.m[1]) * y.m;
}

// Each of the next five functions is a one-byte return.

// @func 0x00754e10
void sub_0754e10() {}

// @func 0x00754e20
void sub_0754e20() {}

// @func 0x00754e30
void sub_0754e30() {}

// @func 0x00754e40
void sub_0754e40() {}

// @func 0x00754e50
void sub_0754e50() {}
