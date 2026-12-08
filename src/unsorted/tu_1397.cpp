// Reconstruction of TU 1397 (0xbf7690..0xbf8678, 11 functions): spring / damper helpers.
// No source-path string; module ndlib/util by neighbour interpolation (TU table).
//
// Content (from the code; no name evidence, every function keeps its sub_ name):
//   * 0xbf7870  fixed 10-sub-step critically damped spring with overshoot clamp;
//   * 0xbf7940 / 0xbf7a70 / 0xbf7c90  the "SmoothCD" exponential-approximation spring
//     (exp(-x) ~ 1/(1 + x + 0.48x^2 + 0.235x^3), Game Programming Gems 4 form) for
//     angles in radians, angles in degrees (with a direction mode) and quaternions;
//   * 0xbf8070 / 0xbf80f0 / 0xbf81f0  analytic damped harmonic spring for the critical,
//     under- and over-damped cases; 0xbf8320 selects among them by the damping ratio
//     (the three are inlined into it, so they are file-level helpers that the compiler
//     also emitted standalone); 0xbf85a0 is its radian-angle wrapper.
// The velocity is always kept by the caller and passed by pointer.

#include <stdint.h>
#include <math.h>

#include "unk/nd-tu-statics.h"
#include "unk/ndlib-util.h"
#include "unk/simd-vec.h"

static const float kTwoPi = 6.28318548f;   // 0x40c90fdb
static const float kPi    = 3.14159274f;   // 0x40490fdb

// exp(-x) approximation shared by the SmoothCD variants (operation order of the image).
static inline float SmoothCdExp(float x)
{
    return 1.0f / (1.0f + x + 0.48f * x * x + 0.235f * x * x * x);
}

// @func 0x00bf7690 sym=_ZL11sub_0bf7690PcmPKcz

// @func 0x00bf7750 sym=_ZL11sub_0bf7750PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0bf7690, sub_0bf7750)

// @func 0x00bf7870
// Moves `cur` towards `target` in 10 explicit sub-steps of dt/10 with a critically
// damped spring of stiffness s->k (acceleration k^2*(target-cur) - 2k*v).  A sub-step
// never passes the target: the step is clamped to |target-cur| and the velocity is
// zeroed when it would overshoot.  Returns cur unchanged when k <= 0 (NaN proceeds).
float sub_0bf7870(Unk_SpringTracker *s, float cur, float target, float dt)
{
    float k = s->k;
    if (k <= 0.0f)
        return cur;
    dt = dt / 10.0f;
    float v = s->vel;
    for (int i = 10; i != 0; --i) {
        float diff = target - cur;
        float vNew = v + dt * ((-2.0f * k) * v + diff * (k * k));
        float step = dt * ((v + vNew) * 0.5f);
        float absStep = __builtin_fabsf(step);
        float absDiff = __builtin_fabsf(diff);
        v = (0.0f < absStep - absDiff) ? 0.0f : vNew;
        float sign = (step < 0.0f) ? -1.0f : (step == 0.0f ? 0.0f : 1.0f);
        cur = cur + (absDiff < absStep ? absDiff : absStep) * sign;
    }
    s->vel = v;
    return cur;
}

// @func 0x00bf7940
// SmoothCD on an angle in radians: both angles are reduced with fmodf(., 2pi), moved
// onto the same side when more than pi apart, and the result is wrapped to [-pi, pi].
float sub_0bf7940(float *vel, float from, float to, float dt, float omega)
{
    float a = fmodf(from, kTwoPi);
    float b = fmodf(to, kTwoPi);
    if (__builtin_fabsf(b - a) > kPi) {
        if (b > a)
            a = a + kTwoPi;
        else
            b = b + kTwoPi;
    }
    float e = SmoothCdExp(dt * omega);
    float change = a - b;
    float temp = (*vel + change * omega) * dt;
    *vel = e * (*vel - temp * omega);
    float r = fmodf(b + e * (change + temp), kTwoPi);
    if (-kPi > r)
        r = r + kTwoPi;
    else if (r > kPi)
        r = r + -kTwoPi;
    return r;
}

// @func 0x00bf7a70
// SmoothCD on an angle in degrees.  mode 1 and 2 first bring both angles into
// [0, 360) (repeated fmodf(x + 360, 360) while negative), then mode 1 forces `to` >=
// `from` and mode 2 forces `from` >= `to` (one turn added): a fixed turning direction.
// Any other mode takes the shorter way (as sub_0bf7940).  Result wrapped to [-180, 180].
// INFERRED: mode 1/2 = increasing/decreasing direction (from the arithmetic only).
float sub_0bf7a70(float *vel, int mode, float from, float to, float dt, float omega)
{
    float a = fmodf(from, 360.0f);
    float b = fmodf(to, 360.0f);
    if ((unsigned)(mode - 1) <= 1) {
        while (0.0f > a)
            a = fmodf(a + 360.0f, 360.0f);
        while (0.0f > b)
            b = fmodf(b + 360.0f, 360.0f);
        if (mode == 1 && b < a)
            b = b + 360.0f;
        if (mode == 2 && a < b)
            a = a + 360.0f;
    } else if (__builtin_fabsf(b - a) > 180.0f) {
        if (b > a)
            a = a + 360.0f;
        else
            b = b + 360.0f;
    }
    float e = SmoothCdExp(dt * omega);
    float change = a - b;
    float temp = (*vel + change * omega) * dt;
    *vel = e * (*vel - temp * omega);
    float r = fmodf(b + e * (change + temp), 360.0f);
    if (-180.0f > r)
        r = r + 360.0f;
    else if (r > 180.0f)
        r = r + -360.0f;
    return r;
}

// Hamilton product in the operation order of the image (same as corelib tu_1485.cpp).
static inline __m128 QuatMul(__m128 a, __m128 b)
{
    __m128 zero = _mm_setzero_ps();
    __m128 na = _mm_sub_ps(zero, a);
    __m128 P = _mm_shuffle_ps(a, na, 0x1b);
    __m128 Q = _mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(_mm_blend_ps(na, a, 9)), 1));
    __m128 R = _mm_permute_ps(_mm_blend_ps(na, a, 0xa), 0xb1);
    __m128 r = _mm_add_ps(_mm_mul_ps(a, UnkV_Splat3(b)), zero);
    r = _mm_add_ps(r, _mm_mul_ps(UnkV_Splat0(b), P));
    r = _mm_add_ps(_mm_mul_ps(UnkV_Splat1(b), Q), r);
    return _mm_add_ps(_mm_mul_ps(UnkV_Splat2(b), R), r);
}

static inline __m128 Normalize4(__m128 q)
{
    return _mm_mul_ps(q, UnkV_RsqrtNR(UnkV_Dot4(q, q)));
}

// @func 0x00bf7c90
// SmoothCD on a rotation.  The offset conj(target)*cur (sign-fixed to w >= 0) becomes a
// rotation vector -2*atan2(|xyz|, w) * axis (axis (1,0,0) when |xyz|^2 <= 1e-30); the
// vector spring runs in that space with *vel (4 lanes), and the result is applied to
// `cur` as cur * exp(r) (both quaternions renormalised; `cur` returned unchanged when
// the remaining rotation is not > 0).
// UNRESOLVED: the sign convention means the returned rotation is cur * (target^-1 * cur)
// scaled, i.e. it is only a "towards target" step if the caller's conventions match;
// reproduced from the machine code.
Unk_Vec4 sub_0bf7c90(Unk_Vec4 *vel, const Unk_Vec4 &target, const Unk_Vec4 &cur,
                     float dt, float omega)
{
    const __m128 conjMask = _mm_castsi128_ps(_mm_set_epi32(0, (int)0x80000000,
                                                           (int)0x80000000, (int)0x80000000));
    __m128 d = QuatMul(_mm_xor_ps(target.m, conjMask), cur.m);
    if (0.0f > _mm_cvtss_f32(UnkV_Splat3(d)))
        d = _mm_sub_ps(_mm_setzero_ps(), d);
    __m128 sq = UnkV_Dot3(d, d);
    float len = _mm_cvtss_f32(UnkV_SafeSqrt(sq));
    float angle = atan2f(len, _mm_cvtss_f32(UnkV_Splat3(d))) * -2.0f;
    __m128 axis = UnkV_NormalizeOr(d, sq, _mm_set_ss(1.0f));
    __m128 change = _mm_mul_ps(axis, _mm_set1_ps(angle));

    float e = SmoothCdExp(dt * omega);
    __m128 vOmega = _mm_set1_ps(omega);
    __m128 v = vel->m;
    __m128 temp = _mm_mul_ps(_mm_set1_ps(dt), _mm_add_ps(v, _mm_mul_ps(vOmega, change)));
    __m128 vE = _mm_set1_ps(e);
    __m128 r = _mm_mul_ps(vE, _mm_add_ps(change, temp));
    vel->m = _mm_mul_ps(vE, _mm_sub_ps(v, _mm_mul_ps(vOmega, temp)));

    float rLen = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(r, r)));
    if (rLen > 0.0f) {
        __m128 rAxis = _mm_mul_ps(r, UnkV_RecipNR(_mm_set1_ps(rLen)));
        float half = rLen * 0.5f;
        __m128 xyz = _mm_mul_ps(_mm_set1_ps(_FSin(half, 0)),
                                _mm_blend_ps(rAxis, _mm_setzero_ps(), 8));
        __m128 q = _mm_blend_ps(_mm_set1_ps(_FSin(half, 1)), xyz, 7);
        q = Normalize4(q);
        return Unk_Vec4(Normalize4(QuatMul(cur.m, q)));
    }
    return cur;
}

// @func 0x00bf8070
// Critically damped spring, exact solution: k = stiffness (omega = sqrt(k)).
float sub_0bf8070(float *vel, float x, float target, float dt, float k)
{
    float change = x - target;
    float w = sqrtf(k);
    float c = change * w + *vel;
    float e = expf(dt * -w);
    float disp = e * (c * dt + change);
    *vel = c * e - disp * w;
    return disp + target;
}

// @func 0x00bf80f0
// Under-damped spring (damping ratio zeta < 1), exact solution.
float sub_0bf80f0(float *vel, float x, float target, float dt, float k, float zeta)
{
    float change = x - target;
    float w = sqrtf(k);
    float wd = w * sqrtf(1.0f - zeta * zeta);
    float wz = w * zeta;
    float A = (change * wz + *vel) / wd;
    float e = expf(dt * -wz);
    float arg = dt * wd;
    float c = _FSin(arg, 1);
    float s = _FSin(arg, 0);
    float disp = e * (change * c + A * s);
    *vel = (e * wd) * (A * c - change * s) - disp * wz;
    return disp + target;
}

// @func 0x00bf81f0
// Over-damped spring (zeta > 1): roots of r^2 + 2*zeta*w*r + w^2 via the numerically
// stable q = -(b + sign(b)*sqrt(disc))/2 form; falls back to (+-sqrt(disc) - b)/2 when
// b == 0 or disc <= 0 (both roots 0 when disc < 0).
float sub_0bf81f0(float *vel, float x, float target, float dt, float k, float zeta)
{
    static const float kSign[2] = {1.0f, -1.0f};   // 0x118ce70
    float change = x - target;
    float w = sqrtf(k);
    float k2 = w * w;
    float b = (zeta + zeta) * w;
    float disc = b * b + k2 * -4.0f;
    float r1, r2;
    if (b != 0.0f && disc > 0.0f) {
        r1 = (b + sqrtf(disc) * kSign[0.0f > b]) * -0.5f;
        r2 = k2 / r1;
    } else {
        r1 = 0.0f;
        r2 = 0.0f;
        if (disc >= 0.0f) {
            float sq = sqrtf(disc);
            r1 = (sq - b) * 0.5f;
            r2 = (-b - sq) * 0.5f;
        }
    }
    float c2 = -(change * r1 - *vel) / (r2 - r1);
    float c1 = change - c2;
    float e1 = expf(r1 * dt) * c1;
    float e2 = expf(dt * r2) * c2;
    *vel = e2 * r2 + e1 * r1;
    return (e2 + e1) + target;
}

// @func 0x00bf8320
// Damped spring step by damping ratio: == 1 critical, < 1 under-, otherwise over-damped.
float sub_0bf8320(float *vel, float x, float target, float dt, float k, float zeta)
{
    if (zeta == 1.0f)
        return sub_0bf8070(vel, x, target, dt, k);
    if (1.0f > zeta)
        return sub_0bf80f0(vel, x, target, dt, k, zeta);
    return sub_0bf81f0(vel, x, target, dt, k, zeta);
}

// @func 0x00bf85a0
// sub_0bf8320 on an angle in radians (same wrapping as sub_0bf7940).
float sub_0bf85a0(float *vel, float from, float to, float dt, float k, float zeta)
{
    float a = fmodf(from, kTwoPi);
    float b = fmodf(to, kTwoPi);
    if (__builtin_fabsf(b - a) > kPi) {
        if (b > a)
            a = a + kTwoPi;
        else
            b = b + kTwoPi;
    }
    float r = fmodf(sub_0bf8320(vel, a, b, dt, k, zeta), kTwoPi);
    if (-kPi > r)
        r = r + kTwoPi;
    else if (r > kPi)
        r = r + -kTwoPi;
    return r;
}
