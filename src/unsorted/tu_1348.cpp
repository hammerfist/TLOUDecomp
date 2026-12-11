// Reconstruction of TU 1348 (0xba0f60..0xba1543, 8 functions): the HUD colour desaturation.
// Reconstruction by render-1.
//
// Path UNRESOLVED.  The TU has no path string (only the two per-TU helper copies).  It follows
// TU 1347 and precedes TU 1349; db/curated/tu_modules.csv gives ndlib/render (neighbour
// interpolation).  The file name stays tu_1348.cpp (src/unsorted/AGENTS.md).
//
// g_153ba08 (.data, initial 1.0) is a global colour amount set by sub_0ba1140 and read by
// sub_0ba1150 (HUD and menu drawing).  The adjust functions mix a colour with its grey level:
// with t = clamp(a, 0, 1) and the mean m = (r + g + b) / 3 (rcp of 3 plus one Newton step),
//   out.rgb = t * rgb + (1 - t) * (t + (1 - t) * 0.65) * m',
// where m' = m, or for bright colours (m >= 0.9, when enabled) m * k with
// k = lerp(clamp(2 * (a - 0.5), 0, 1), 1, 0.5); alpha is scaled by the same k.  a >= 0.9999
// returns the colour unchanged [V rodata 0x1185d28.., 0x1185d48.., 0x1185d68..].
#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/render.h"

// @func 0x00ba0f60 sym=_ZL11sub_0ba0f60PcmPKcz
// @func 0x00ba1020 sym=_ZL11sub_0ba1020PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0ba0f60, sub_0ba1020)

static float g_153ba08 = 1.0f;

// @func 0x00ba1140
void sub_0ba1140(float amount)
{
    g_153ba08 = amount;
}

// @func 0x00ba1150
float sub_0ba1150(void)
{
    return g_153ba08;
}

// 1/3 as rcpps(3) refined by one Newton step [V 0xba1186].
static inline float T1348_RcpThree()
{
    const float r = _mm_cvtss_f32(_mm_rcp_ps(_mm_set1_ps(3.0f)));
    return r + r * (0.0f - (r * 3.0f + -1.0f));
}

// The vector adjust shared by sub_0ba1160 and sub_0ba1290 (each has its own constant copies).
static inline Unk_Vec4 T1348_Adjust(const Unk_Vec4* pColor, bool brightFade, float a)
{
    const __m128 c = _mm_loadu_ps((const float*)pColor);
    if (a >= 0.9999f)
        return Unk_Vec4(c);
    float cv[4];
    _mm_storeu_ps(cv, c);

    float m = (cv[2] + (cv[0] + cv[1])) * T1348_RcpThree();
    float k = 1.0f;
    if (m >= 0.9f && brightFade)
    {
        float s = a + -0.5f;
        s = s + s;
        s = s < 0.0f ? 0.0f : s;
        s = s > 1.0f ? 1.0f : s;
        k = s + (1.0f - s) * 0.5f;
        m = k * m;
    }
    float t = a < 0.0f ? 0.0f : a;
    t = t > 1.0f ? 1.0f : t;
    const float inv = 1.0f - t;
    const float g = inv * ((t + inv * 0.65f) * m);
    return Unk_Vec4(_mm_setr_ps(t * cv[0] + g, t * cv[1] + g, t * cv[2] + g, cv[3] * k));
}

// @func 0x00ba1160
// The adjust with the global amount g_153ba08.  No caller in the image.
Unk_Vec4 sub_0ba1160(const Unk_Vec4* pColor, bool brightFade)
{
    return T1348_Adjust(pColor, brightFade, g_153ba08);
}

// @func 0x00ba1290
// The adjust with an explicit amount (caller hud-quad.cpp 0xaf8d40).
Unk_Vec4 sub_0ba1290(const Unk_Vec4* pColor, bool brightFade, float a)
{
    return T1348_Adjust(pColor, brightFade, a);
}

static inline uint8_t T1348_ToByte(float v)
{
    v = v < 0.0f ? 0.0f : v;
    v = v > 1.0f ? 1.0f : v;
    return (uint8_t)(int32_t)(v * 255.0f);
}

// @func 0x00ba13d0
// The adjust on a packed colour (byte 3 = alpha, bytes 0..2 the colour channels, each / 255).
// The bright-colour fade is always applied here: the second argument is never read [V]
// (sub_0ba13c0 passes 0).
uint32_t sub_0ba13d0(uint32_t color, bool brightFade, float a)
{
    (void)brightFade;
    if (a >= 0.9999f)
        return color;
    const float c3 = (float)(int32_t)(color >> 24) * 0.003921568859368563f;
    const float c2 = (float)(int32_t)((color >> 16) & 0xff) * 0.003921568859368563f;
    const float c1 = (float)(int32_t)((color >> 8) & 0xff) * 0.003921568859368563f;
    const float c0 = (float)(int32_t)(color & 0xff) * 0.003921568859368563f;

    float m = (c2 + (c0 + c1)) * T1348_RcpThree();
    float k = 1.0f;
    if (m >= 0.9f)
    {
        float s = a + -0.5f;
        s = s + s;
        s = s < 0.0f ? 0.0f : s;
        s = s > 1.0f ? 1.0f : s;
        k = s + (1.0f - s) * 0.5f;
        m = k * m;
    }
    float t = a < 0.0f ? 0.0f : a;
    t = t > 1.0f ? 1.0f : t;
    const float inv = 1.0f - t;
    const float g = inv * ((t + inv * 0.65f) * m);

    float alpha = c3 * k;
    alpha = alpha < 0.0f ? 0.0f : alpha;
    alpha = alpha > 1.0f ? 1.0f : alpha;
    return ((uint32_t)(int32_t)(alpha * 255.0f) << 24) |
           ((uint32_t)T1348_ToByte(t * c2 + g) << 16) |
           ((uint32_t)T1348_ToByte(t * c1 + g) << 8) |
           (uint32_t)T1348_ToByte(t * c0 + g);
}

// @func 0x00ba13c0
// The packed adjust with the global amount (caller sub_032d100).
uint32_t sub_0ba13c0(uint32_t color)
{
    return sub_0ba13d0(color, false, g_153ba08);
}
