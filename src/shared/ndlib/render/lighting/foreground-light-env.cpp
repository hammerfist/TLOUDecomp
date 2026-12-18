// shared/src/ndlib/render/lighting/foreground-light-env.cpp (TU 1439, 0xc23690..0xc2607a,
// 7 functions; all reconstructed here).  Reconstruction by o55-rnd-3.  Path from the assert /
// job-registration file string (unique-cpp-path-string).
//
// Foreground light environments: a 9x9 symmetric matrix built from nine coefficients
// (sub_0c23870; the constants 0.2820948 = 1/(2 sqrt(pi)), 0.2185097, 0.1261566, ... are
// order-2 spherical-harmonic product coefficients [I]), the per-record update
// (sub_0c23c80) driven either inline or by jobs of eight records
// (CreateLightEnvUpdateJob), and the static initialiser that registers the job name.
//
// sub_0c23c80 (8268 bytes) reconstructed by render-44 after o55-rnd-3 and render-47 released it.
// Findings [V]: two distance fades (params m_48/m_4c fade m_40 -> m_44, m_50/m_54 fade m_30 / m_34
// -> m_38 / m_3c; smoothstep when m_78 == 1; the reciprocal is taken of the far distance, not of
// the range: kept); the light blend copy and sub_0c26360; state flags; the key light (from the
// blend, then from the light lists p00 +0x2c); the luma byte (state +0x30 bits 0-7, luma weights
// (0.3, 0.59, 0.11) in a guarded static at 0x1aa0130) and the f byte (bits 8-15); the luma /
// distance brightness ramp (m_90 / m_a0 / m_b0) for light-env types above 3; powf(x, 2.2) when
// g_1524a70 byte +0xd8 is set; SH scaling by record +0x10 and m_40; extraction of the dominant
// light from the SH (direction from band 1, irradiance with the Ramamoorthi-Hanrahan constants,
// whose x*z term uses z*z in both copies: kept); state +0x700 slot vector; head direction from
// m_68; sub_0b1eaa0; and three 9x9 matrices from sub_0c23870, which the image inlines once per
// colour channel (its constants are duplicated at 0x11909b8..0x11909e4; sub_0c23870 itself has no
// caller).  File total: 7 functions, all reconstructed.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <math.h>           // powf (render-44)
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/simd-vec.h"
#include "unk/render.h"
#include "unk/job.h"
#include "unk/startup.h"
#include "unk/corelib-memory.h"
#include "unk/level.h"      // g_181a770

static const char kFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/lighting/foreground-light-env.cpp";

// @func 0x00c23690 sym=_ZL11sub_0c23690PcmPKcz
// @func 0x00c23750 sym=_ZL11sub_0c23750PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c23690, sub_0c23750)

// @func 0x00c23870
// Fills the upper triangle of a 9x9 matrix (row-major, 81 floats) from the nine input
// coefficients, then mirrors it into the lower triangle.  Constants from .rodata
// 0x119095c..0x1190988; 0x1190974 (0x3e388c93) and 0x1190988 (0x3e388c94) differ in the last bit.
void sub_0c23870(const float* s, float (*m)[9])
{
    m[0][0] = 0.282094806f * s[0];
    m[0][1] = 0.282094806f * s[1];
    m[0][2] = 0.282094806f * s[2];
    m[0][3] = 0.282094806f * s[3];
    m[0][4] = 0.282094806f * s[4];
    m[0][5] = 0.282094806f * s[5];
    m[0][6] = 0.282094806f * s[6];
    m[0][7] = 0.282094806f * s[7];
    m[0][8] = 0.282094806f * s[8];

    m[1][1] = 0.282094806f * s[0] - 0.126156628f * s[6] - 0.218509689f * s[8];
    m[1][2] = 0.218509689f * s[5];
    m[1][3] = 0.218509689f * s[4];
    m[1][4] = 0.218509689f * s[3];
    m[1][5] = 0.218509689f * s[2];
    m[1][6] = -0.126156628f * s[1];
    m[1][7] = 0.0f;
    m[1][8] = s[1] * -0.218509689f;

    m[2][2] = 0.282094806f * s[0] + 0.252313256f * s[6];
    m[2][3] = 0.218509689f * s[7];
    m[2][4] = 0.0f;
    m[2][5] = 0.218509689f * s[1];
    m[2][6] = 0.252313256f * s[2];
    m[2][7] = 0.218509689f * s[3];
    m[2][8] = 0.0f;

    m[3][3] = 0.282094806f * s[0] - 0.126156628f * s[6] + 0.218509689f * s[8];
    m[3][4] = 0.218509689f * s[1];
    m[3][5] = 0.0f;
    m[3][6] = -0.126156628f * s[3];
    m[3][7] = 0.218509689f * s[2];
    m[3][8] = 0.218509689f * s[3];

    m[4][4] = 0.282094806f * s[0] - 0.180223748f * s[6];
    m[4][5] = 0.156078354f * s[7];
    m[4][6] = -0.180223748f * s[4];
    m[4][7] = 0.156078354f * s[5];
    m[4][8] = 0.0f;

    m[5][5] = 0.282094806f * s[0] + 0.090111874f * s[6] - 0.156078354f * s[8];
    m[5][6] = 0.090111874f * s[5];
    m[5][7] = 0.156078354f * s[4];
    m[5][8] = s[5] * -0.156078354f;

    m[6][6] = 0.282094806f * s[0] + s[6] * 0.180223763f;
    m[6][7] = 0.090111874f * s[7];
    m[6][8] = -0.180223748f * s[8];

    m[7][7] = 0.282094806f * s[0] + 0.090111874f * s[6] + 0.156078354f * s[8];
    m[7][8] = 0.156078354f * s[7];

    m[8][8] = 0.282094806f * s[0] - 0.180223748f * s[6];

    for (uint32_t i = 1; i < 9; i++)
        for (uint32_t j = 0; j < i; j++)
            m[i][j] = m[j][i];
}

// Probe sample for one record: when its flag bit 26 is set and it has a light-env state,
// sub_0c26ea0 returns a count and a weight; otherwise both stay 0.
static inline void SampleForegroundLightEnv(Unk_LightEnvRec* pRec, Unk_ForegroundLightEnvParams* pParams,
                                            uint32_t* pN, float* pF)
{
    if ((pRec->m_38 & 0x4000000) && pRec->m_18)
        sub_0c26ea0((uint8_t*)pRec->m_18 + 0x40, pParams->m_18, pParams->m_20, &pParams->m_28[pRec->m_28],
                    pRec->m_2c, pRec->m_00, pParams->m_70, 0, pN, pF);
}

// ---- sub_0c23c80 (render-44) ----
// Unk_LightEnvState is declared in unk/render.h with only +0x30 and +0x680..+0x6b0; the other
// offsets this function touches are read and written through these accessors [V]:
//   +0x00 / +0x10 / +0x20 vectors, +0x30 flags, +0x34 dword, +0x40..+0xc0 nine SH vectors (xyz =
//   colour), +0xd0 output of sub_0b1eaa0, +0x170 / +0x320 / +0x4d0 three 9x12 float matrices,
//   +0x680..+0x6d0, +0x6e0 / +0x6f0 head direction, +0x700.  Size 0x710 (lightenv-mgr.cpp).
static inline uint8_t* Unk_StBytes(Unk_LightEnvState* s) { return reinterpret_cast<uint8_t*>(s); }
static inline __m128 Unk_StLoad(Unk_LightEnvState* s, uint32_t off)
{
    return _mm_loadu_ps(reinterpret_cast<const float*>(Unk_StBytes(s) + off));
}
static inline void Unk_StStore(Unk_LightEnvState* s, uint32_t off, __m128 v)
{
    _mm_storeu_ps(reinterpret_cast<float*>(Unk_StBytes(s) + off), v);
}
// Unk_ForegroundLightEnvParams::m_40..m_54 are declared uint32_t (sub_0b24d30 copies env dwords
// into them) but are read as floats here [V vmovss / vucomiss 0xc23cd2..0xc23ceb].
static inline float Unk_AsFloat(const uint32_t& u) { return *reinterpret_cast<const float*>(&u); }

// Distance fade between a and b (both 0: no fade).  INFERRED original quirk: the reciprocal is
// of b, not of (b - a); (b - a) is only tested against 0 [V 0xc23d56..0xc23d6e].
static inline bool Unk_FadeEnabled(float a, float b) { return a != 0.0f || b != 0.0f; }
static inline float Unk_DistFade(__m128 d, float a, float b, uint32_t shape)
{
    float inv = 1.0f;
    if (b - a != 0.0f)
        inv = 1.0f / b;
    const float dist = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)));
    __m128 t = _mm_set_ss(inv * (dist - a));
    t = _mm_min_ss(_mm_set_ss(1.0f), _mm_max_ss(_mm_setzero_ps(), t));
    float tt = _mm_cvtss_f32(t);
    if (shape == 1)
        tt = (tt * tt) * (tt * -2.0f + 3.0f);
    return tt;
}

// Order-2 SH irradiance of the nine colour vectors c in direction n (Ramamoorthi-Hanrahan
// constants).  Original quirk kept: the c[7] term uses z * z where the usual formula has x * z
// [V 0xc241f8 / 0xc242ac and 0xc24836 / 0xc2485f].
static inline __m128 Unk_ShIrradiance(const __m128 c[9], __m128 n)
{
    const __m128 nn = _mm_mul_ps(n, n);
    const __m128 nx = UnkV_Splat0(n);
    const __m128 ny = UnkV_Splat1(n);
    const __m128 nz = UnkV_Splat2(n);
    const __m128 xy = _mm_mul_ps(nx, ny);
    const __m128 yz = _mm_mul_ps(ny, nz);
    const __m128 x2my2 = UnkV_Splat0(_mm_sub_ss(nn, _mm_movehdup_ps(nn)));
    const __m128 z2 = UnkV_Splat2(nn);

    __m128 t = _mm_mul_ps(_mm_mul_ps(c[8], _mm_set1_ps(0.429042995f)), x2my2);
    t = _mm_add_ps(_mm_mul_ps(z2, _mm_mul_ps(c[6], _mm_set1_ps(0.743125021f))), t);
    t = _mm_add_ps(_mm_mul_ps(c[0], _mm_set1_ps(0.886227012f)), t);
    t = _mm_add_ps(_mm_mul_ps(c[6], _mm_set1_ps(-0.247707993f)), t);
    __m128 u = _mm_add_ps(_mm_mul_ps(c[4], xy), _mm_mul_ps(z2, c[7]));
    u = _mm_add_ps(_mm_mul_ps(c[5], yz), u);
    u = _mm_mul_ps(u, _mm_set1_ps(0.858085990f));
    __m128 v = _mm_add_ps(_mm_mul_ps(c[3], nx), _mm_mul_ps(c[1], ny));
    v = _mm_add_ps(_mm_mul_ps(c[2], nz), v);
    v = _mm_mul_ps(v, _mm_set1_ps(1.02332795f));
    return _mm_add_ps(v, _mm_add_ps(u, t));
}

// @func 0x00c23c80
// Updates the light-env state of one record: distance fades of the parameter pairs m_40/m_44
// (by m_48/m_4c) and m_30..m_3c (by m_50/m_54), light blend (sub_0c26360), state flags and
// key / ambient vectors, luma byte and gamma, SH scaling, extraction of the dominant
// direction light out of the SH, head direction, then three 9x9 SH product matrices
// (sub_0c23870 inlined in the image, once per colour channel).  Return value unused.
void sub_0c23c80(Unk_LightEnvRec* pRec, Unk_ForegroundLightEnvParams* pParams, Unk_LightBlend* pBlend,
                 uint32_t n, float f)
{
    const uint8_t* p00 = pParams->m_00;
    const uint8_t* p08 = pParams->m_08;
    const uint32_t m64 = pParams->m_64;
    const float    a5c = Unk_AsFloat(pParams->m_5c);
    const __m128   p90 = UnkR_Load(pParams->m_90);
    const __m128   pa0 = UnkR_Load(pParams->m_a0);
    const __m128   pb0 = UnkR_Load(pParams->m_b0);
    float a30 = pParams->m_30;
    float a34 = pParams->m_34;
    const float a38 = pParams->m_38;
    const float a3c = pParams->m_3c;
    float a40 = Unk_AsFloat(pParams->m_40);
    const float a44 = Unk_AsFloat(pParams->m_44);
    const float a48 = Unk_AsFloat(pParams->m_48[0]);
    const float a4c = Unk_AsFloat(pParams->m_48[1]);
    const float a50 = Unk_AsFloat(pParams->m_50[0]);
    const float a54 = Unk_AsFloat(pParams->m_50[1]);
    Unk_LightEnvState* pState = pRec->m_18;
    const Unk_HeadDirectionInfo* pHeads = pParams->m_68;
    const uint32_t shape = pParams->m_78;

    if (Unk_FadeEnabled(a48, a4c)) {
        const __m128 d = _mm_sub_ps(_mm_blend_ps(_mm_setzero_ps(), _mm_loadu_ps((const float*)p08), 7),
                                    UnkR_Load(pRec->m_00));
        const float t = Unk_DistFade(d, a48, a4c, shape);
        a40 = a44 * t + a40 * (1.0f - t);
    }
    if (Unk_FadeEnabled(a50, a54)) {
        const __m128 d = _mm_sub_ps(_mm_blend_ps(_mm_setzero_ps(), _mm_loadu_ps((const float*)p08), 7),
                                    UnkR_Load(pRec->m_00));
        const float t = Unk_DistFade(d, a50, a54, shape);
        a30 = a38 * t + a30 * (1.0f - t);
        a34 = a3c * t + a34 * (1.0f - t);
    }

    float* pRec10 = reinterpret_cast<float*>(pRec->pad_10);      // +0x10 (sub_0afc110 value)
    if (0.0f > *pRec10)
        *pRec10 = *reinterpret_cast<const float*>(p08 + 0x58);

    pState->m_30 = (pState->m_30 & 0xfc3fffff) | ((pRec->m_38 >> 6) & 0x3c00000);

    Unk_LightBlend blend;
    const int32_t blendCount = pBlend->m_count;
    if (blendCount != 0) {
        blend.m_a[0] = pBlend->m_a[0];
        blend.m_b[0] = pBlend->m_b[0];
    }
    blend.m_count = blendCount;
    sub_0c26360(reinterpret_cast<const Unk_LightLists*>(p00), &pRec->m_00, &blend);

    pState->m_30 = (pState->m_30 & 0xbfffffff) | ((pRec->m_38 << 6) & 0x40000000);
    const __m128 w1 = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    if (blend.m_count > 0 && p08[0x62] != 0) {
        const __m128 b = UnkR_Load(blend.m_b[0]);
        Unk_StStore(pState, 0x00, _mm_blend_ps(_mm_mul_ps(b, UnkV_Splat3(b)), w1, 8));
        Unk_StStore(pState, 0x10, _mm_blend_ps(w1, UnkR_Load(blend.m_a[0]), 7));
    } else {
        Unk_StStore(pState, 0x00, _mm_setzero_ps());
        Unk_StStore(pState, 0x10, _mm_setzero_ps());
    }

    sub_0c26e50(pState, pRec, p00, reinterpret_cast<const Unk_Vec4f*>(p08));
    if ((pState->m_30 & 0x3c00000) == 0x1400000)
        pState->m_30 &= 0xc3ffffff;
    *reinterpret_cast<uint32_t*>(Unk_StBytes(pState) + 0x34) = *reinterpret_cast<const uint32_t*>(p08 + 0x5c);

    // Key light of the light lists (p00 +0x2c flags; +0x00/+0x10, or the light at *(p00 +0x58)).
    const uint32_t listFlags = *reinterpret_cast<const uint32_t*>(p00 + 0x2c);
    if (listFlags & 1) {
        Unk_StStore(pState, 0x00, _mm_loadu_ps((const float*)p00));
        Unk_StStore(pState, 0x10, _mm_loadu_ps((const float*)(p00 + 0x10)));
    } else if ((listFlags & 2) && *reinterpret_cast<const uint32_t*>(p00 + 0x24) != 0) {
        const float* pLight = *reinterpret_cast<const float* const*>(p00 + 0x58);
        const __m128 c = _mm_loadu_ps(pLight);
        Unk_StStore(pState, 0x00, _mm_blend_ps(_mm_mul_ps(c, UnkV_Splat3(c)), w1, 8));
        Unk_StStore(pState, 0x10, _mm_blend_ps(w1, _mm_loadu_ps(pLight + 4), 7));
    } else {
        Unk_StStore(pState, 0x00, w1);
        Unk_StStore(pState, 0x10, _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f));
    }

    const __m128 d = _mm_sub_ps(_mm_blend_ps(_mm_setzero_ps(), _mm_loadu_ps((const float*)p08), 7),
                                UnkR_Load(pRec->m_00));
    const __m128 dist = UnkV_SafeSqrt(UnkV_Dot3(d, d));
    static const Unk_Vec4 s_luma(_mm_setr_ps(0.3f, 0.59f, 0.11f, 0.0f));   // .bss 0x1aa0130, guard 0x1aa0140

    __m128 c[9];
    for (int k = 0; k < 9; ++k)
        c[k] = Unk_StLoad(pState, 0x40 + k * 0x10);
    const uint32_t flags30 = pState->m_30;
    const __m128 dir = _mm_mul_ps(d, UnkV_RecipNR(UnkV_Splat0(dist)));
    __m128 lit = UnkV_HSum3(_mm_mul_ps(_mm_sub_ps(_mm_setzero_ps(), Unk_StLoad(pState, 0x10)), dir));
    float scale = 1.0f;
    lit = UnkV_Splat0(_mm_max_ss(_mm_setzero_ps(), _mm_min_ss(_mm_set_ss(1.0f), lit)));
    __m128 s0 = Unk_StLoad(pState, 0x00);
    const __m128 fv = UnkV_Splat0(_mm_set_ss(f));
    __m128 e = _mm_add_ps(Unk_ShIrradiance(c, dir), _mm_mul_ps(fv, _mm_mul_ps(s0, lit)));
    const float luma = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(e, s_luma.m)));

    uint32_t fByte = (uint32_t)(f * 255.0f);
    uint32_t lumaByte = (uint32_t)(luma * 64.0f);
    if (lumaByte > 0xff)
        lumaByte = 0xff;
    if (fByte > 0xff)
        fByte = 0xff;
    pState->m_30 = (flags30 & 0xffff0000) | (uint16_t)(fByte << 8) | (uint8_t)lumaByte;

    if ((flags30 & 0x3000000) > 0xc00000) {
        // Brightness ramp by luma (m_90 two ranges, m_a0 levels) and by distance (m_b0).
        const __m128 one = _mm_set1_ps(1.0f);
        __m128 t0 = UnkV_Splat0(_mm_set_ss((luma - _mm_cvtss_f32(p90)) /
                                           (_mm_cvtss_f32(_mm_movehdup_ps(p90)) - _mm_cvtss_f32(p90))));
        const float p90z = _mm_cvtss_f32(_mm_permute_ps(p90, 0xaa));
        __m128 t1 = UnkV_Splat0(_mm_set_ss((luma - p90z) / (_mm_cvtss_f32(_mm_permute_ps(p90, 0xff)) - p90z)));
        t0 = _mm_max_ps(_mm_min_ps(t0, one), _mm_setzero_ps());
        t1 = _mm_max_ps(_mm_min_ps(t1, one), _mm_setzero_ps());
        const float u = 1.0f - _mm_cvtss_f32(t0);
        const float level = _mm_cvtss_f32(_mm_movehdup_ps(pa0)) * u + _mm_cvtss_f32(pa0) * (1.0f - u);
        const float t1s = _mm_cvtss_f32(t1);
        const float k = _mm_cvtss_f32(_mm_permute_ps(pa0, 0xaa)) * t1s + (1.0f - t1s) * level;
        const float range = _mm_cvtss_f32(_mm_sub_ps(UnkV_Splat1(pb0), UnkV_Splat0(pb0)));
        float inv = 1.0f;
        if (range != 0.0f)
            inv = 1.0f / range;
        __m128 tt = _mm_set_ss((_mm_cvtss_f32(dist) - _mm_cvtss_f32(pb0)) * inv);
        tt = _mm_min_ss(_mm_set_ss(1.0f), _mm_max_ss(_mm_setzero_ps(), tt));
        const float tts = _mm_cvtss_f32(tt);
        scale = k * tts + (1.0f - tts);
        s0 = _mm_mul_ps(s0, _mm_setr_ps(scale, scale, scale, 1.0f));
        Unk_StStore(pState, 0x00, s0);
    }

    if (reinterpret_cast<const uint8_t*>(&g_1524a70)[0xd8] != 0) {   // gamma 2.2 on the key colour
        const float* s = reinterpret_cast<const float*>(&s0);
        const float x = powf(s[0], 2.2f);
        const float y = powf(s[1], 2.2f);
        const float z = powf(s[2], 2.2f);
        s0 = _mm_setr_ps(x, y, z, s[3]);
        Unk_StStore(pState, 0x00, s0);
    }

    if (pRec->m_38 & 0x1000000)
        Unk_StStore(pState, 0x00, _mm_mul_ps(_mm_setr_ps(a5c, a5c, a5c, 1.0f), s0));

    if (flags30 & 0x3000000) {
        Unk_StStore(pState, 0x680, _mm_mul_ps(_mm_set1_ps(*(const float*)(p08 + 0x50)), _mm_loadu_ps((const float*)(p08 + 0x30))));
        Unk_StStore(pState, 0x6a0, _mm_mul_ps(_mm_set1_ps(*(const float*)(p08 + 0x54)), _mm_loadu_ps((const float*)(p08 + 0x40))));
        Unk_StStore(pState, 0x690, _mm_loadu_ps((const float*)(p08 + 0x10)));
        Unk_StStore(pState, 0x6b0, _mm_loadu_ps((const float*)(p08 + 0x20)));
        Unk_StStore(pState, 0x6c0, _mm_setzero_ps());
        Unk_StStore(pState, 0x6d0, _mm_setr_ps(0.0f, 0.0f, -1.0f, 0.0f));
    }

    if (pRec->m_38 & 0x4000000) {
        const __m128 g = _mm_set1_ps(*pRec10);
        for (int k = 0; k < 9; ++k) {
            c[k] = _mm_mul_ps(g, c[k]);
            Unk_StStore(pState, 0x40 + k * 0x10, c[k]);
        }
        if (pRec->m_38 & 0x1000000) {
            const __m128 h = UnkV_Splat0(_mm_set_ss(a40 * scale));
            for (int k = 0; k < 9; ++k) {
                c[k] = _mm_mul_ps(h, c[k]);
                Unk_StStore(pState, 0x40 + k * 0x10, c[k]);
            }
            if (n != 0) {
                // Dominant direction light: removed from the SH and kept at +0x6c0 / +0x6d0.
                __m128 lightColour;
                __m128 lightDir;
                if (g_181a770[0x3f0]) {
                    lightDir = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
                    lightColour = _mm_setzero_ps();
                } else {
                    const __m128 s1 = _mm_add_ps(UnkV_Splat2(c[1]), _mm_add_ps(UnkV_Splat0(c[1]), UnkV_Splat1(c[1])));
                    const __m128 s2 = _mm_add_ps(UnkV_Splat2(c[2]), _mm_add_ps(UnkV_Splat0(c[2]), UnkV_Splat1(c[2])));
                    const __m128 s3 = _mm_add_ps(UnkV_Splat2(c[3]), _mm_add_ps(UnkV_Splat0(c[3]), UnkV_Splat1(c[3])));
                    const __m128 v = _mm_setr_ps(_mm_cvtss_f32(s3), _mm_cvtss_f32(s1), _mm_cvtss_f32(s2), 0.0f);
                    lightDir = UnkV_NormalizeOr(v, UnkV_Dot3(v, v), _mm_setzero_ps());
                    const __m128 irr = Unk_ShIrradiance(c, lightDir);

                    const float* ld = reinterpret_cast<const float*>(&lightDir);
                    const float dx = ld[0], dy = ld[1], dz = ld[2];
                    const __m128 dd = _mm_mul_ps(lightDir, lightDir);
                    const float* sq = reinterpret_cast<const float*>(&dd);
                    float y[9];
                    y[0] = 0.282094985f;
                    y[1] = 0.488602996f * dy;
                    y[2] = 0.488602996f * dz;
                    y[3] = 0.488602996f * dx;
                    y[4] = (1.09254801f * dx) * dy;
                    y[5] = (1.09254801f * dy) * dz;
                    y[6] = 0.315391988f * (dz * (dz + dz) - sq[0] - sq[1]);
                    y[7] = dx * (1.09254801f * dz);
                    y[8] = (sq[0] - sq[1]) * 0.546274006f;

                    lightColour = _mm_mul_ps(UnkV_Splat0(_mm_set_ss(a30)), irr);
                    const float* lc = reinterpret_cast<const float*>(&lightColour);
                    for (int k = 0; k < 9; ++k) {
                        const __m128 delta = _mm_setr_ps(lc[0] * y[k], lc[1] * y[k], lc[2] * y[k], 1.0f);
                        c[k] = _mm_sub_ps(Unk_StLoad(pState, 0x40 + k * 0x10), delta);
                        Unk_StStore(pState, 0x40 + k * 0x10, c[k]);
                    }
                }
                if (pState->m_30 & 0x3000000) {
                    Unk_StStore(pState, 0x6c0, lightColour);
                    Unk_StStore(pState, 0x6d0, _mm_permute_ps(lightDir, 0x64));
                }
                const __m128 s = UnkV_Splat0(_mm_set_ss(a34));
                for (int k = 0; k < 9; ++k)
                    Unk_StStore(pState, 0x40 + k * 0x10, _mm_mul_ps(s, c[k]));
            }
        }
    }

    Unk_StStore(pState, 0x20, _mm_blend_ps(fv, Unk_StLoad(pState, 0x20), 7));
    if ((pState->m_30 & 0x3c00000) > 0x1000000) {
        __m128 v;
        if (m64 == 0 || !(pRec->m_38 & 0x2000000)) {
            v = _mm_setr_ps(0.0f, 0.0f, 1.0f, 1.0f);
        } else {
            const uint32_t q = 0x2000 / m64;
            const uint32_t slot = (pRec->m_38 >> 9) & 0xff;
            v = _mm_setr_ps(0.0f, (float)(int32_t)(slot * q) * 0.0001220703125f, 1.0f,
                            (float)(int32_t)q * 0.0001220703125f);
        }
        Unk_StStore(pState, 0x700, v);
    }

    const uint32_t m38 = pRec->m_38;
    if (m38 >= 0x40000000) {
        if (!(m38 & 0x800000)) {
            Unk_StStore(pState, 0x6e0, _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
            Unk_StStore(pState, 0x6f0, _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
        } else {
            const Unk_HeadDirectionInfo& head = pHeads[m38 & 0x1ff];
            Unk_StStore(pState, 0x6e0, UnkR_Load(head.m_00));
            Unk_StStore(pState, 0x6f0, UnkR_Load(head.m_10));
        }
    }
    sub_0b1eaa0(reinterpret_cast<Unk_Vec4f*>(Unk_StBytes(pState) + 0xd0),
                reinterpret_cast<const Unk_Vec4f*>(Unk_StBytes(pState) + 0x40));

    // Three 9x9 SH product matrices, one per colour channel, stored as rows of 12 floats.
    float sh[3][9];
    for (int k = 0; k < 9; ++k) {
        const float* v = reinterpret_cast<const float*>(Unk_StBytes(pState) + 0x40 + k * 0x10);
        sh[0][k] = v[0];
        sh[1][k] = v[1];
        sh[2][k] = v[2];
    }
    float m[3][9][9];
    sub_0c23870(sh[0], m[0]);   // inlined in the image (own copy of the constants at 0x11909b8)
    sub_0c23870(sh[1], m[1]);
    sub_0c23870(sh[2], m[2]);
    for (int i = 0; i < 9; ++i) {
        float* a = reinterpret_cast<float*>(Unk_StBytes(pState) + 0x170 + i * 0x30);
        float* b = reinterpret_cast<float*>(Unk_StBytes(pState) + 0x320 + i * 0x30);
        float* r = reinterpret_cast<float*>(Unk_StBytes(pState) + 0x4d0 + i * 0x30);
        for (int j = 0; j < 9; ++j) {
            a[j] = m[0][i][j];
            b[j] = m[1][i][j];
            r[j] = m[2][i][j];
        }
        for (int j = 9; j < 12; ++j) {
            a[j] = 0.0f;
            b[j] = 0.0f;
            r[j] = 0.0f;
        }
    }
}

// @func 0x00c25cd0
// Job entry: records [m_10, m_14) of the parameter block.
void CreateLightEnvUpdateJob(uint64_t arg)
{
    Unk_ForegroundLightEnvJob*    pJob    = (Unk_ForegroundLightEnvJob*)arg;
    Unk_ForegroundLightEnvParams* pParams = pJob->m_00;
    for (uint32_t i = pJob->m_10; i < pJob->m_14; i++) {
        // Q14: Initialize the sample outputs before reading the record fields separately.
        uint32_t n = 0;
        float    f = 0.0f;
        Unk_LightEnvRec* pRec = &pParams->m_10[i];
        if ((pRec->m_38 & 0x4000000) && pRec->m_18) {
            const auto index = pRec->m_28;
            sub_0c26ea0((uint8_t*)pRec->m_18 + 0x40, pParams->m_18, pParams->m_20,
                        &pParams->m_28[index], pRec->m_2c, pRec->m_00, pParams->m_70, 0, &n, &f);
        }
        sub_0c23c80(pRec, pParams, pJob->m_08, n, f);
    }
}

// @func 0x00c25dc0
// Seeds the light blend with three fixed lights when m_08[0x61] is set and m_00[0x28] is 0,
// then updates `count` records: as jobs of eight records each when g_181a770[0x31] is set
// (allocation context 0x34, never freed here), otherwise inline.
void CreateForegroundLightEnvsList(uint32_t count, Unk_ForegroundLightEnvParams* pParams)
{
    Unk_LightBlend blend;
    blend.m_count = 0;

    if (pParams->m_08[0x61] != 0 && *(const uint32_t*)(pParams->m_00 + 0x28) == 0) {
        Unk_Vec4f light[2];
        light[0] = (Unk_Vec4f){{1.0f, 1.0f, 1.0f, 0.6f}};          // .rodata 0x1190b30
        light[1] = (Unk_Vec4f){{0.246f, -0.781f, 0.57f, 0.0f}};    // .rodata 0x1190b40
        sub_0c26260(light, &blend);
        light[1] = (Unk_Vec4f){{-0.246f, 0.781f, 0.57f, 0.0f}};    // .rodata 0x1190b50
        sub_0c26260(light, &blend);
        light[1] = (Unk_Vec4f){{0.246f, 0.781f, -0.57f, 0.0f}};    // .rodata 0x1190b60
        sub_0c26260(light, &blend);
    }

    if (g_181a770[0x31] != 0) {
        Unk_AllocContext ctx;
        ctx.field_00 = 0x34;
        Unk_ForegroundLightEnvJob* pJobs = new (&ctx) Unk_ForegroundLightEnvJob[(count + 7) / 8];

        uint32_t numJobs = 0;
        if (count != 0) {
            uint32_t start = 0;
            do {
                Unk_ForegroundLightEnvJob* pJob = &pJobs[numJobs];
                pJob->m_00 = pParams;
                pJob->m_08 = &blend;
                pJob->m_10 = start;
                start += 8;
                pJob->m_14 = start < count ? start : count;

                Unk_JobDesc desc;
                desc.field_00 = CreateLightEnvUpdateJob;
                desc.field_08 = (uint64_t)pJob;
                desc.field_10[0] = 0;
                desc.field_10[1] = 0;
                desc.field_10[2] = 0;
                desc.field_10[3] = 0;
                desc.field_10[4] = 0;
                desc.field_38 = 0;
                sub_0c6ad30(&desc, 1, &pJob->m_18, kFile, 0x232, "CreateForegroundLightEnvsList", 4, 0x3f);
                numJobs++;
            } while (start < count);

            for (uint32_t i = 0; i < numJobs; i++)
                sub_0c6b090(pJobs[i].m_18, 0, 0);
        }
    } else {
        for (uint32_t i = 0; i < count; i++) {
            Unk_LightEnvRec* pRec = &pParams->m_10[i];
            uint32_t n = 0;
            float    f = 0.0f;
            SampleForegroundLightEnv(pRec, pParams, &n, &f);
            sub_0c23c80(pRec, pParams, &blend, n, f);
        }
    }
}

// Job-name record of CreateLightEnvUpdateJob (.bss 0x1aa0148).
static Unk_JobNameRecord g_1aa0148;

// @func 0x00c26060
// Static initialiser: register the job entry point by name.
void sub_0c26060(void)
{
    sub_0002570(&g_1aa0148, "CreateLightEnvUpdateJob", CreateLightEnvUpdateJob);
}
